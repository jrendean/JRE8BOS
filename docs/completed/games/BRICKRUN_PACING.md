# BRICKRUN bounded pacing and rendering pass

Completed in the unchanged emulator on both CPUs, 2026-12-07. This closes a
measured optimization batch, not the complete-game milestone. Existing physical
controls/gameplay acceptance remains valid; no hardware repeat is requested for
these equivalent-output C changes. Actual board timing and subjective difficulty
are not established by emulator results.

## Timing contract and remaining limit

BRICKRUN targets one fixed physics step per observed VERA VSYNC. The one-bit
VSYNC latch retains a deadline, not the number of elapsed frames. A pending
deadline is consumed, input is still serviced, and one simulation/audio step
runs. Missed wall time is dropped: there is no unbounded catch-up, position jump,
or CPU-clock busy delay. Menus pause physics. Heavy work slows wall-clock play
and effect durations; strict worst-case 60 Hz and equal wall-clock game speed
under overload remain open.

Input retains its existing four-event ceiling and checks VSYNC between complete
transactions; a pending frame still permits one event. Full scene transitions
retain cancellation/input checkpoints. Dirty play frames do not poll per pixel,
glyph or rectangle row. The four-report burst fixture starts just after VSYNC:
the deadline typically limits consumption before the event ceiling, and the
remaining reports are checked after settling. No reports are discarded to meet
a budget. A forced 60-ms CPU stall leaves the VERA clock running and resumes with
exactly one physics step, rather than a catch-up storm, on both CPUs.

## Changes and resource tradeoffs

- Dirty rendering scans five mask bytes and skips empty bytes instead of forty
  indexed variable-bit tests. Physics, collision order, controls and difficulty
  are unchanged.
- The shared bitmap-text renderer has an optional `APP_BITMAP_TEXT_PREFETCH`
  path, enabled only for BRICKRUN. It fetches eight font rows with explicit low
  addresses, then paints using four precomputed color pairs. Eight-byte glyph
  alignment prevents a font-page crossing. This reduces VERA register traffic
  from 104 to 68 accesses per glyph and still tolerates stalled DATA0 reads.
  It uses twelve additional local bytes; other consumers retain the default path.
  Both paths remain one maintained source/API and use existing safe MMIO helpers.
- BRICKRUN alone uses cc65 `--static-locals -Os`. Its cooperative checkpoints
  capture input without reentering the renderer/model/helpers; this private flag
  is inappropriate for a recursively or interrupt-reentered consumer. Z80 keeps
  `-SO3 --opt-code-size`. No assembly, OS ABI, emulator or global flags changed.

Fresh baseline COMs were built from `8234107` before production edits, using the
same toolchain as the candidate. Older game-guide sizes were stale and are not
the baseline for these savings.

| Resource | 6502 before → after | Z80 before → after |
| --- | --- | --- |
| COM bytes | 20,127 → 19,826 | 18,320 → 18,346 |
| BSS bytes | 317 → 534 | 319 → 319 |
| End of allocated flat image, exclusive | `$7CDC` → `$7C88` | `$793F` → `$793F` |
| Space before required stack boundary | 36 → 120 bytes before `$7D00` | 1,729 bytes before `$8000` |

The 6502 saves 301 loaded bytes while adding 217 BSS bytes: net allocated memory
falls by 84 bytes. Z80 spends 26 loaded bytes for faster drawing; its fixed BSS
placement leaves the allocation end unchanged. Existing memory validators pass
for both COMs. Read-only frame/scene stack sampling observes 51 software-stack
bytes and 54 total hardware-stack bytes on 6502, with 461 bytes left in the
512-byte software reserve. Z80's observed minimum SP is `$823C`, 572 bytes above
its `$8000` boundary. These are sampled paths, not exhaustive startup/cleanup or
all-input stack proofs.

## Measured work at simulated 10 MHz

Each interval spans frame-wait entry to the next entry. Nested public function
calls are attributed exclusively to input, model, painting, audio, wait, scene
and other/glue work. **Work below excludes wait slack**, including nested input
work inside waits. Full intervals and every phase are in the CSVs.

| Controlled scenario | 6502 work before → after, ms | Z80 work before → after, ms |
| --- | --- | --- |
| Flight | 4.166 → 3.162 | 5.314 → 4.065 |
| First brick removed | 12.718 → 10.350 | 20.274 → 17.252 |
| Health change and score 990 → 1000 | 18.977 → 14.681 | 32.718 → 26.115 |
| Raw input burst | 25.662 → 24.591 | 26.935 → 25.686 |
| Burst plus score carry/health change | 39.875 → 35.539 | 53.442 → 46.838 |
| Burst plus narrow-gap contacts in two dirty rows | 47.102 → 42.122 | 64.567 → 57.981 |
| Full next-level transition | 992.702 → 802.046 | 2123.655 → 1917.499 |

The 52 probes per CPU cover flight/wall/paddle/life, all forty isolated brick
locations at maximum vertical speed, score carries, input bursts, multiple dirty
rows, next level, game over and victory. Model state is deliberately injected
for isolated costs; this is not a continuous-play exhaustive worst-case proof.
The extra 9990 → 10000 carry is defensive: normal five-level play tops out at
2460. Scenes have separate budgets and do not represent gameplay FPS.

The profiler gates sampled work at 6 ms for flight, 8 ms for wall, 22 ms for
isolated bricks, 30 ms for carry/paddle/life/input, 33 ms for the defensive carry,
60 ms for combined bursts and 2.5 seconds for scenes. These regression ceilings
are not a universal minimum-FPS promise. Further work should address expensive
input transactions and repeated empty polls during full transitions before
changing game speed or introducing a new clock/IRQ design.

## Evidence and reproduction

- [Fresh baseline phases/hashes](BRICKRUN_PACING_BEFORE.csv) and
  [candidate phases/hashes](BRICKRUN_PACING_AFTER.csv): all 104 corresponding
  model/bitmap pairs match. Independent brick-interior pixel assertions also pass.
- Both real COMs pass the existing full controls/lifecycle guest, including
  mouse/menu sprite handoff, dirty HUD/menu preservation, cached relaunch,
  Ctrl-C, PSG mute and shell/bank/cursor restoration.
- Existing sustained 80/100-Hz coalesced mouse probes reach 59 steps per simulated
  second, preserving displacement and draining the queue after settling.
- Both production compilers pass the bitmap-text pixel oracle with and without
  prefetch: glyph pages, colors, wrapping/clipping, cancellation, normal and
  stalled read counters. Full memory checks pass.
- Local logs: `output/logs/brickrun-pacing-acceptance.log`,
  `brickrun-pacing-lifecycle.log`, `brickrun-pacing-memory.log`,
  `brickrun-text-reference.log` and `brickrun-text-prefetch.log`.

After building both BRICKRUN targets and the existing emulator core:

```powershell
scripts/profile_brickrun.ps1 -BaselineCsv docs/completed/games/BRICKRUN_PACING_BEFORE.csv
scripts/test_bitmap_text.ps1 -Prefetch
```

The profiler builds one isolated host guest, reuses existing CPU/device models,
and writes CSV/log evidence under `output/tests/brickrun-pacing/<label>`. Use
`-Machine 6502` or `-Machine z80` for a scoped follow-up. `-NativeRoot` selects
matching COM/maps; `-RecordBaseline` records historical timing without accepting
it against candidate gates. State/pixel comparison is intended for equivalent
optimizations; deliberate gameplay changes require independent updated oracles.
Run broader fixtures only when touched behavior warrants them.

| CPU | Candidate COM SHA256 |
| --- | --- |
| 6502 | `8271DB18D50E42EFF39F6278ED582A178C3D2FFCF65D9D936C4AC87839144D8C` |
| Z80 | `45291FD3C00E6AA8C537C20A076F25688C1F85DC88C4FC4FE5E9E1B758F24200` |

Deploy only `GAMES/BRICKRUN.COM`; no ROM/SYSTEM update is needed. Difficulty,
serve angles, lives, all-layout play review and final release acceptance remain
in the [active game guide](../../games/BRICKRUN.md).
