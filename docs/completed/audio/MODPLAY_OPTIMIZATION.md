# MODPLAY optimization review

Historical completed review for the batch committed as `73612e0`. The newer
[PCM hard scrub](PCM_PERFORMANCE.md) records current rates, placement, kernel
and footprint changes, with separate hardware acceptance.

Reviewed 2026-12-04 against the accepted stereo baseline, e42898f, and this
working change. This is the MOD/audio slice of [CODE_AUDIT](../../audit/CODE_AUDIT.md), not
completion of the repository-wide audit. Background game music is a future
milestone; the standalone player still owns the PCM FIFO exclusively.

Both scoped hardware checks passed on both systems by user report (2026-12-04).
This optimization/effects/display batch is complete; no repeat check is requested.

## Coverage and decisions

| Area reviewed | Finding and disposition |
| --- | --- |
| `modplay.c`, command/lifecycle state | Keep one shared scheduler and workspace union. Per-run FIFO credit stays BSS; cached COM launches must not retain it. Do not mix menu/argument buffers into live audio state. |
| `app_mod.c/.h`, `app_mod_fx.c` | Skip tick dispatch for effects with no tick work; precompute immutable per-sample finetune factors. Keep format validation and effect policy in common C. Additional pitch-result memoization was tried and rejected: the 6502 image left only 481/490 bytes, below the mandatory 512-byte guard. |
| `app_mod_prepare.c` | Remove the separate 128-byte buffer: preparation borrows the unused voice-zero cache before the first tick. Unroll the compile-time two/four-byte averaging group in C, preserving signed division toward zero. The engine remains independent of OS/banking code. |
| `app_pcm_mix.c/.h`, span C/header, both native spans | Replace full volume maps with 11 stored gain rows and exact shifts for power-of-two gains; keep all 17 volume levels bit-exact. Use 128-frame blocks and logarithmic short-loop cache duplication. Native phase/gain loops are measured assembly candidates; policy/refill remains shared C. |
| 6502 span | Half maps use 1408 bytes, saving 2688 against the old 4096-byte maps. X holds remaining count; Y holds the phase high byte on shift/mute paths. An unrolled signed-shift suffix avoids a per-bit loop. |
| Z80 span | Complete signed maps use 2816 bytes, saving 1280 against the old maps. Spending 1408 bytes more than the half-map experiment removes its per-sample sign correction and sustains BLADERAV. Preserve alternate registers and IX/IY. |
| `app_pcm.c/.h`, planar C and both native writers | Keep exclusive FIFO ownership, conservative capacity credit and one native interleaver per CPU. The portable writer is an independent reference. No second mix pass or interleave buffer is required. |
| `app_mod_ui.c/.h`, OS VERA text calls, `driver_vera_text.c` | Dirty fields only, one coalescing grant per observed VSYNC, at most four characters per grant, only during audio wait time. Keep the existing OS driver; no private text renderer. Bitmap conversion is not an audio optimization. A future batched text/tile service needs measured benefit and a separate ABI decision. |
| `app_resource.c`, `app_resource_file.c`, `app_resource_position.c`, `app_resource_transfer.c` and headers | Retain one segmented view, loader and safe transfer workspace; no MOD-specific FAT/mapper. Existing direct flat-buffer access and O(1) 65535-byte segment arithmetic are retained. Do not link the unused single-object compatibility adapter. |
| `memory_control.c`, resident 6502 bank helper, OS bank vectors | Add direct resident reads of 1..256 bytes into destinations wholly below $4000; larger/other destinations retain the 16-byte bounce path. Zero count means 256 only inside the private helper. Public count/range/flat-mapping contracts are unchanged. |
| Shared object range validation | Expanded tests exposed a Z80 SO3 miscompilation: the EOF comparison omitted the remaining-length high-byte reload. A 256-byte request at object offset $0200 could be enlarged to $7E00. Reuse one volatile available-length value for validation/clipping; both CPU builds and aligned/EOF tests cover it. This is a compiler workaround, not volatile device storage. |
| `os_services.c` bank-file reader, FAT stream/cursor path, VERA SD backend | Loading finishes before PCM starts; storage does not run in the playback deadline. Keep the shared wide stream/cursor and cancellable loader. Do not duplicate FAT parsing or add a resident loader merely for MODPLAY. Larger-file streaming needs its own latency/memory design. |
| `app_control.c`, `app_frame_next.c`, platform VERA access and syscall/I/O adapters | Retain bounded cancellation and clock observation. Frame flags schedule diagnostics/input only; tracker time derives from the PCM clock. Preserve unindexed 6502 MMIO writes and Z80 low-byte port mapping. Future game integration must dispatch input through the game's consumer, not discard it through an abort-only reader. |
| Build/link maps and MOD/guest/bank fixtures | Keep object files in output, pin COM/map/system snapshots for long tests, and check placement/stack guards. Retain independent C/math oracles rather than sharing optimized implementation logic with tests. No emulator device changes. |

The native shift kernels patch a branch operand in writable app RAM once per
span, as part of their existing single-producer contract. ROM-only consumers
must select the C span. The resident bank helper already uses patched operands;
its private destination now uses cc65 fastcall A/X without allocating resident
state. Neither change adds an OS ABI entry or forks the player by CPU.

## Memory outcome

| Artifact | Accepted stereo | This change |
| --- | ---: | ---: |
| 6502 MODPLAY.COM | 20237 | 20019 bytes |
| Z80 MODPLAY.COM | 17659 | 18393 bytes |
| 6502 SYSTEM.BIN | 31823 | 31895 bytes |
| Z80 SYSTEM.BIN | 26916 | 26900 bytes |
| 6502 space before app stack/guard | 515 | 631 bytes |

New effects and the live panel consume part of the reclaimed storage. Z80's
larger image deliberately buys faster table lookup, while using less table RAM
than the accepted player. The 512-byte guard is unchanged; there is no new
cache bank or reduction in source-file capacity. Exact staged identities and
test results are in [the manifest](../../audio/MODPLAY_MANIFEST.csv) and
[results](../../audio/MODPLAY_RESULTS.csv).

## Performance evidence and reproduction

The dedicated final preparation review compares the same complete BLADERAV
sample data and the same corrected SYSTEM, before/after cache reuse and the C
averaging simplification. Audio is not running during this measurement:

| CPU | Preparation before | Preparation after | Reduction |
| --- | ---: | ---: | ---: |
| 6502 | 100317558 | 86404008 cycles | 13.9% |
| Z80 | 72320125 | 57756065 cycles | 20.1% |

Logs: output/modplay-audit-before.log and output/modplay-release-blade.log.
This comparison is separate from the earlier mixer/read changes. Full BLADERAV
also completes without FIFO empties at the unchanged stereo rates; minimum
observed reserves are 618 bytes on 6502 and 366 on Z80. Those reserves are not
a worst-case game budget or a guarantee for another file.

Measure inclusive mixer, resource-view, bank-read, span, tick, UI and abort costs
through the existing host trace hook. Nested costs overlap: do not sum mixer,
span and bank-read totals as independent CPU loads. `MODPREP` reports the
preparation call separately, before the PCM clock starts. Compare the same CPU,
10 MHz clock, file bytes, output rate and duration; simulated cycles are not
physical audible acceptance.

```text
make system_6502 system_z80 app_6502_MODPLAY app_z80_MODPLAY
scripts/test_mod.ps1 -Guest
scripts/test_mod.ps1 -Guest -LargeOnly -LargeSeconds 300 -LargeSong BLADERAV.MOD
scripts/test_mod.ps1 -Guest -LargeOnly -LargeSeconds 300 -LargeSong TAKME.MOD
scripts/test_mod.ps1 -Guest -CorpusOnly -LargeSeconds 30
scripts/validate_memory.ps1 -Platform all -AppComs MODPLAY.COM
```

The bank probe covers contiguous and boundary-split 0/1/15/16/17/31/32/33/
255/256/257/511/512/513-byte requests, guard bytes, aligned EOF clipping,
rejected oversize writes, ownership and reclamation. The 256-byte direct read
is exercised explicitly, not inferred from boundary-split reads. Gain tests
cover all 65 volumes and all 256 signed sample bytes, both target compilers,
1080 native/reference span cases, complete reference renders and stereo isolation.

## Future background-game music

- [ ] Define a caller-clocked shared music session with one PCM owner and a
  bounded render/refill operation. A game must retain its own input dispatch,
  graphics and shutdown ownership; no invisible competing consumer.
- [ ] Measure worst-case service gaps, FIFO reserve and exclusive audio CPU
  time during busy musical passages alongside game input, sprites and redraws.
  Select a game budget/rate from those measurements; do not reuse standalone
  rate claims as a game guarantee. Current boards poll and have no wired IRQ.
- [ ] Evaluate prepared assets, sample bandwidth, per-game voice limits,
  scheduling and storage stalls before choosing streaming or further assembly.
  Buffering cannot compensate for sustained CPU overload. Keep the portable
  engine and C contracts; add small native kernels only with measured benefit.
- [ ] Revisit hardware-accelerated graphical meters and broader tracker effects
  separately. A tracker/editor and 694 KiB streaming remain separate milestones.
