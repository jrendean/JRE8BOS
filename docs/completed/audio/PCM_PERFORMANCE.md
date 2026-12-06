# PCM hard scrub, 2026-12-04

This review compares the hardware-accepted `73612e0` with the completed PCM
scrub. The user confirms the change-specific hardware checks pass on both
systems (2026-12-04), closing this batch. Installation and reproduction are in
[MODPLAY](../../audio/MODPLAY.md). Software results and exact staged identities belong in
[results](../../audio/MODPLAY_RESULTS.csv) and [manifest](../../audio/MODPLAY_MANIFEST.csv).

## Measured footprint and profiles

Both CPUs run at 10 MHz in the unchanged emulator. Stereo, all 17 gain levels,
two-to-one sample preparation, effects and the live text panel remain enabled.

| Measure | 6502 baseline → accepted scrub | Z80 baseline → accepted scrub |
| --- | --- | --- |
| VERA rate register | 32 → 52 | 16 → 24 |
| Stereo frames/second, rounded | 12207 → 19836 | 6104 → 9155 |
| MODPLAY.COM bytes | 20019 → 19293 | 18393 → 18685 |
| SYSTEM.BIN bytes | 31895 → 31751 | 26900 → 26871 |
| App BSS bytes | 342 → 469 | 344 → 471 |
| 6502 margin before $7F00 | 631 → 1230 | fixed high-BSS layout |
| Stored gain-map bytes | 1408 → 1408 | 2816 → 2816 |
| Maximum render block, frames | 128 → 192 | 128 → 192 |

The larger block spends another 128 stereo workspace bytes to amortize C/ABI
setup. The minimum 6502 margin remains 512 bytes; no stack or bank reservation
is reduced. Z80's additional kernel/placement bytes buy throughput rather than
a smaller file. There is no claim that all future optimization is exhausted.

## Coverage and accepted changes

| Source area | Decision and reason |
| --- | --- |
| `app_mod.c/.h`, `app_mod_fx.c` | Group hot channel state into a checked 16-byte record, avoiding repeated parallel-array address calculations. Memoize the effective period/instrument result. Use exact 16-bit division when the rounded numerator fits, retaining wide division and saturation otherwise. |
| `app_pcm_mix.c/.h` | Separate 21-byte voice metadata from caller-owned 256-byte caches. Iterate voice pointers. Replace the cache byte count with a validity flag. Defer a refill after the last output frame until another call actually needs the data; an intervening note retrigger can avoid it entirely. |
| Gain maps | Generate immutable tables at compile time from one gain list, removing the runtime builder and initialization flag. Signed floor rounding and every volume/sample result stay unchanged. Half maps on 6502 and full signed maps on Z80 remain intentional. |
| 6502 span | Index RAM output with X and patch bounded absolute cache/table/output operands once per span. Remove per-frame output-pointer arithmetic. Preserve phase carry before the count comparison; retain independent C parity tests. No indexed MMIO stores are introduced. |
| Z80 span | Keep cache high byte in the alternate register set, specialize aligned cache and gain-map loads, use short local carry branches and unrolled signed shifts. Retain arbitrary-cache/table fallback paths; preserve IX/IY and alternate registers. |
| Z80 planar writer | Peel the frame-count remainder and emit four stereo frames per loop check. No interleave buffer, second mix pass or self-modifying writer is needed. |
| `memory_control.c` | Its private read-chunk helper is called only after object/range/bank validation. Remove repeated checks there; preserve public validation, Z80 flat-destination checks, mapping restoration and the 6502 bounce fallback. |
| Z80 resident copy | One private callee-ABI kernel handles shared bank reads and writes with a short remainder plus 16 unrolled LDI instructions. Common C still owns mapping and validation. Other builds retain memcpy. |
| UI/preparation/storage | Keep the bounded dirty-field text consumer and existing shared resource/FAT services. Preparation still borrows voice-zero cache. No private mapper, filesystem, IRQ handler or BASIC dependency is added. |

These are app-linked SDK source-layout changes, requiring consumers to rebuild,
not an OS ABI revision. ABI remains 002F. No ROM, ATtiny or emulator device
implementation changes are required. Native span code requires writable RAM and
one producer; portable C remains the ROM-compatible reference.

## Placement and reproducible builds

`make app_z80_MODPLAY` passes the existing maintained source lists to
`scripts/build_z80_modplay.ps1`. It compiles objects once under
`output/z80/MODPLAY.build`, then links with two measured section prefixes.
Usually three cheap link passes align both the C-owned cache storage and the
complete gain rows. The map is authoritative: failure to converge, wrong table
placement or low state reaching $4000 fails the build. `alignment.json` records
the padding and actual addresses; `validate_memory.ps1` independently checks
page alignment and low-RAM boundaries. No C structure size is duplicated in
assembler or patched into a finished binary.

The toolchain's ALIGN directive aligns a section offset and does not by itself
guarantee the final section base. This was reproduced locally and is documented
in the [upstream z88dk issue](https://github.com/z88dk/z88dk/issues/762).
Compiler data/constant section options also override source pragmas, so the
small state module and gain-map module receive explicit per-object sections.
Other apps retain their existing recipes. The portable Z80 SDK layout reserves
255 bytes for runtime cache rounding; only the checked native layout defines
`APP_MOD_COMPACT_CACHE` and removes that reserve.

## Experiments rejected or bounded

- Removing the 128-byte order table added more lookup code than it saved:
  image growth of 93/40 bytes on 6502/Z80. Keep the small table.
- Half-size Z80 gain maps save 1408 bytes but require enough per-sample work to
  underrun BLADERAV even at the lower 7629-Hz experiment. Keep full maps.
- Blind ALIGN-based placement failed the new map gate. Explicit verified
  link-prefix adjustment replaces it.
- 6502 rate 56 underruns; rate 54 completes BLADERAV but leaves only 74 FIFO
  bytes at its worst observation. Rate 52 retains more reserve. A passing
  average is insufficient evidence for a reliable higher default.
- Intermediate Z80 rate 24 builds underrun before cache/gain alignment; the
  correctly aligned candidate completes the same song. Rates from rejected
  prototypes are not deployment profiles.

## Validation and remaining limits

`scripts/test_mod.ps1` checks portable/native gain and phase parity (3456 span
cases per CPU), all 65 volumes against all 256 signed samples, cache transitions,
deferred refill/retrigger, stereo routing, engine/effects, UI bounds and PCM
ownership/cleanup. Pitch cases exercise six rates, five periods and three
finetunes with raw and prepared samples. A separate copy fixture checks zero,
odd lengths, unaligned pointers, tails and guards through 8192 bytes.

`tests/mod/reference_probe.ps1` is an independent mathematical oracle, not a
call to the production engine or native mixer. Current-rate portable complete
renders and native FIFO hashes must agree: rate 52 gives 285644 bytes/843416E5;
rate 24 gives 131834 bytes/9CA6C8B9. Historical 32/16 hashes remain tested too.
The guest tests also cover native PAN, cached bare launches, cancellation,
timeouts, bank ownership, stack margins and malformed inputs. Shared BASIC
arrays/functions/I/O exercise the modified SYSTEM with unchanged BASIC files.

Reproduce from the repository root, with the documented toolchains and local
MOD corpus installed:

```powershell
make app_6502_MODPLAY app_z80_MODPLAY
./scripts/validate_memory.ps1 -Platform all -AppComs MODPLAY.COM
./scripts/test_mod.ps1 -Guest
./scripts/test_mod.ps1 -Guest -LargeOnly -LargeSong BLADERAV.MOD -LargeSeconds 300
./scripts/test_mod.ps1 -Guest -LargeOnly -LargeSong TAKME.MOD -LargeSeconds 300
./scripts/test_mod.ps1 -Guest -CorpusOnly -LargeSeconds 30
./tests/basic/smoke.ps1 -Case arrays,functions,io
```

`test_mod.ps1 -Guest` builds its host harness and native bank probe. The shared
BASIC smoke command uses the documented default harness path; this review used
the same rebuilt guest harness explicitly via `-Executable`. Frozen candidate
COM/map/SYSTEM copies prevented concurrent prototype builds from changing an
active test. The default builds then reproduced those tested binary hashes.

| Accepted profile, complete song | 6502 minimum FIFO bytes | Z80 minimum FIFO bytes |
| --- | --- | --- |
| BLADERAV, about 210 seconds | 274 | 402 |
| TAKME, about 265 seconds | 454 | 566 |

Both complete naturally with the live display enabled and no observed FIFO
empty/full-write violation. These minima are observations of these songs, not
worst-case guarantees for arbitrary modules or physical boards.
Full BLADERAV and TAKME runs, plus the seven-file 30-second additional corpus,
are the sustained-rate gates; previews do not prove full-song compatibility.
See the result ledger for completed runs and FIFO minima. Emulator completion
does not establish audible quality or physical-board acceptance.

Background game music remains future work. These high standalone rates consume
most CPU time in demanding passages. A game needs its own worst-case audio/game
budget, lower selectable rate, bounded pumping, shared ownership/input dispatch
and deadlines with reserve. Nearest-neighbor mixing and two-to-one preparation
also limit source fidelity; a higher output clock cannot restore discarded
sample bandwidth. Streaming, interpolation, IRQ service and a tracker/editor
require separate designs and measurements.
