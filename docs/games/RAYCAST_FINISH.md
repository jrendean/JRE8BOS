# Remaining performance and memory pass

2026-12-10. The user authorized completing the performance/memory pass before
polish and levels. This report closes the current investigation of all fourteen
inventory areas with accepted changes, measured rejections or explicit limits.
The software checks and combined COM3/COM4 physical comparison pass. Both
boards return to the root prompt; the polish/levels gate is now open. This is a bounded
engineering pass, not a proof that no faster renderer could ever be designed.

## Selected result

Fresh baseline artifacts reproduce the preceding hardware-validated
[refinement](RAYCAST_REFINEMENT.md). Both builds use the same toolchains,
unchanged 10 MHz emulator and exact rendering quality. Fixed-work means below
average two 32-picture trials. They are emulator work time, not hardware time
or sustained-play FPS.

| CPU | Mode | Before ms/picture | Selected | Improvement |
| --- | --- | ---: | ---: | ---: |
| 6502 | 40 | 85.392747 | 76.008959 | 11.0% |
| 6502 | 40R | 75.822872 | 66.718497 | 12.0% |
| Z80 | 40 | 145.123084 | 144.697108 | 0.29% |
| Z80 | 40R | 128.607042 | 128.416667 | 0.15% |

All eighteen sampled scene maxima improve: open, near-wall and five-actor
scenes in 80/40/40R on both CPUs. These are three-frame probes, not exhaustive
worst-case guarantees. Paced 32-command workloads retain 32/32 pictures on
6502; Z80 changes from 23/25 to 23/26. Window durations also change, so the
extra picture alone is not a percentage FPS claim. All cases retain pose,
health and zero dropped model commands. Simulation remains 10 Hz.

| Resource | Before | Selected |
| --- | ---: | ---: |
| 6502 game COM bytes | 19,300 | 19,294 |
| 6502 frontend RAM end / margin | $7CEF / 17 bytes | $7CEC / 20 bytes |
| 6502 engine end / margin | $25FB / 5 bytes | $24DD / 291 bytes |
| Z80 game COM bytes | 19,066 | 19,074 |
| Z80 game BSS end | $7D6A | $7D69 |
| Z80 engine end / margin | $2252 / 942 bytes | $218C / 1,140 bytes |

Engine headroom grows by 286 bytes on 6502 and 198 on Z80. The Z80 frontend
pays eight code bytes for the combined changes; its benchmark pays thirteen.
Image margins are 126/73 bytes for game/benchmark. The 6502 retains its full
512-byte software-stack reserve; observed game/benchmark usage remains
189/282 bytes. Z80 minima remain $8185/$818E. Frontend space is still tight;
recovered engine space is a separate private window, not interchangeable RAM.

## Physical acceptance

Both updated boards pass all eight trials with 32 commands, zero drops,
matching pose/health and root return. Paced pictures are 32/32 on 6502 and
23/26 on Z80, matching the emulator. Installed sizes of all four GAMES files
were checked before launch.

| CPU | Mode | Physical ms/picture | Emulator | Difference |
| --- | --- | ---: | ---: | ---: |
| 6502 | 40 | 76.182188 | 76.008959 | +0.23% |
| 6502 | 40R | 66.822969 | 66.718497 | +0.16% |
| Z80 | 40 | 144.761250 | 144.697108 | +0.04% |
| Z80 | 40R | 128.452500 | 128.416667 | +0.03% |

Compared with the preceding physical refinement run, 6502 improves about
10.8%/12.1%. Z80 improves about 0.2%/0.6%; these small differences remain
subject to UART marker/host scheduling uncertainty. All fixed windows agree
with the unchanged emulator within 0.23%. The [physical rows](RAYCAST_FINISH_PHYSICAL.csv)
and raw transcripts are frozen in `output/tests/raycast-finish/accepted-physical.csv`
and `accepted-{6502,z80}-physical.txt`. Run the report with `-IncludePhysical`
while the matching selection is promoted. No physical repeat or SD update is
pending for this performance selection.

## Implementation

- The eight menu-setting bits use an eight-bit `rc_extra`, avoiding high-byte
  operations. Clamped wall heights use bytes; the unclamped C fallback keeps
  its word-sized temporary. All eight settings are checked in the control
  fixture. No OS ABI or projected-actor/work-record layout changes.
- 6502 uses the existing wall reuse algorithm through a small native cache
  entry in the grouped wall source. Only exact height/color/texture matches
  with a clean foreground may reuse RAM. Frame entry invalidates the key;
  buffer/mode ownership stays with the renderer. The ordinary wall API always
  repaints. A portable C cache adapter and independent raster oracle remain.
  Z80 keeps the faster renderer-side cache; native/C alternatives remain
  selectable without linking unused helpers.
- For 6502 divisors at least 256, the fixed dividend $FFFF cannot subtract
  during its first eight restoring-division rounds. Starting with remainder
  $00FF and remaining dividend/quotient $FF00 skips those rounds exactly.
  All 65,536 denominators pass. Zero/half starting fractions use exact
  shortcuts, and cold-angle invalidation clears only reciprocal validity
  words. All-angle cold/warm rays retain live positions and door contents.
- 6502 preserves inactive actor geometry and clears only visibility, reusing
  the already proven shared-C path. Visible fields are fully assigned;
  disappearing actors still invalidate their previous bounds.
- Both native geometry groups provide an exact sine lookup using 32 byte
  samples and a separate 256 peak. Values equal the former interpolated
  quarter wave for every byte angle, including negative quadrants. The C
  fallback also uses an unsigned midpoint shift before applying the sign.
  Geometry helpers stay grouped; no new production assembly file is added.
- Shared line-of-sight traversal uses byte cell coordinates and signed-byte
  steps while retaining full 32-bit cross-products, tie order, live map reads
  and the 32-step bound. Outside cells still fail bounds before a map read.
  A frozen full-width C implementation checks all origins, varied fractions,
  doors, open maps and negative/outside starts on both compilers.
- Newly recovered 6502 engine space permits a page-aligned 144-byte source
  buffer, following the Z80 technique. A dedicated mutable segment precedes
  ordinary BSS. The module header declares one combined zeroed/owned BSS
  interval covering both; build guards check alignment, bounds and ownership.
  Padding costs 117 of the recovered bytes. Private revision 8 and overlay
  format 12 remain unchanged because the public table/layout is unchanged.
- Z80's bounded partial-row threshold is 96 rather than 80. Actor/flash
  invalidation still forces full writes; sky/floor outside eligible centered
  bands remain unchanged. DATA0/DATA1 bytes retain their interleaved order.
- Mouse motion/wheel reports still accumulate through the shared input
  decoder but skip menu-action calculation. Button/keyboard/SNES actions use
  the existing SDK logic. Sampling, cooldowns and gameplay rules are unchanged.

## Inventory disposition

The original [inventory](RAYCAST_OPTIMIZATION.md) preserves historical baseline
tables. The following is this pass's current disposition, not fourteen claims
of newly written optimizations.

| Area | Disposition |
| --- | --- |
| O01 physical characterization | Prior boards agree with the emulator within 0.5%; the combined update passes on both boards. No model/clock adjustment. |
| O02 code/RAM | Narrow flags/heights, compact native sine, byte-cell LOS and checked column placement recover space; maps and stack gates retained. |
| O03 cold setup/cache | Clear only validity words on 6502; exact native sine; all-angle cold/warm/live-map checks pass. |
| O04 reciprocal arithmetic | Exact eight-round skip selected on 6502; slower Z80 replacement rejected and removed. |
| O05 traversal/texture | Byte-cell LOS and exact fraction fast paths selected. Z80 texture-product experiment rejected and removed; generic full-width casts retained. |
| O06 sampled composition | Verified existing native painters already write only the 72 sampled rows. Compacting the buffer would not remove the 144-byte requirement of normal modes and would add mode/record adapters. |
| O07 preparation/composition | 6502 live-geometry reuse and native wall cache selected; Z80 keeps its faster existing cache. Larger coverage/span metadata must earn scarce frontend space. |
| O08 changed transfers | Thresholds 64/96/144 compared; 96 selected. Full previous-frame comparison requires 23,040 bytes, which do not fit. No framebuffer allocation or speculative span cache. |
| O09 VERA/setup | Page-aligned 6502 transport source selected. Paired transport, stable packets and register restoration retained; eight-row unrolling still fails frontend space. |
| O10 latency/pacing | Mixed input/release/backlog tests pass at 60 total packets/s. Preserve one consumer, bounded checkpoints and 10 Hz simulation. Higher-rate overload is documented below. |
| O11 compiler/ABI | Targeted byte-width and unsigned arithmetic changes, exact C/native adapters and CPU-specific selection. Rejected global Z80 compiler-speed profile is not repeated. |
| O12 quality modes | All three existing modes retained with identical pixels. Adaptive quality/scaling would change the visual contract and is not a pending exact-renderer patch. |
| O13 transitions/HUD | Cold/cached launches, help, settings, mode entry, HUD, checked modules and cancellation pass. BSS placement and promoted engine-map checks are explicit. |
| O14 combined coverage | Full staged game/fault suite, 18 scene probes, mixed streams, numeric oracles and stack/VRAM/source/register guards pass. |

No further measured, fitting candidate is selected from this pass. Larger
renderer rewrites, new quality policies or input-protocol calibration are
separate design work rather than prerequisites to beginning polish and levels.

## Rejected experiments and limits

The fixed-eight-round Z80 divider is numerically exact but slower than the
selected library/table path in complete frames. A texture-only fraction product
also fails to provide a useful combined gain. Both experimental paths are
removed from production; captured sources and probes remain under ignored
`output/tests/raycast-finish` for review. Native Z80 wall-cache experiments do
not beat the selected C renderer cache enough to justify selecting them.

The 144-row partial-transfer threshold slightly helps one normal sample but
regresses 40R about 1.6%; 64/96 remain close and 96 improves the sampled scene
tails. Eight-row 6502 transfer unrolling still exceeds the frontend gate in
the combined build and is not staged. No stack reserve or memory boundary is
relaxed to make an experiment fit.

The mixed-input fixture injects 30 SNES and 30 mouse reports per second for
two seconds in each mode. Both baseline and selection drain the queue, retain
release, count every video frame and drop no model commands. A 120-packet/s
mixed stream fills the existing 15-packet firmware-model queue on both builds.
It is not a passing test. The calibrated per-bit link consumes milliseconds
per packet (the Z80 clock phases alone exceed 120 microseconds each), leaving
limited CPU time for rendering at high report rates. Pulse timing, adapter
firmware, ROM/system images and the paused emulator are unchanged. The test
does not redefine that overload as success or claim all device rates are safe.

## Evidence and handoff

- [Fixed work and paced windows](RAYCAST_FINISH_TIMING.csv)
- [Scene maxima](RAYCAST_FINISH_SCENES.csv)
- [Memory gates](RAYCAST_FINISH_MEMORY.csv)
- [Exclusive profile scopes](RAYCAST_FINISH_COST.csv)
- [Mixed-input matrix](RAYCAST_FINISH_INPUT.csv)
- [Artifact identities](RAYCAST_FINISH_ARTIFACTS.csv)
- [Captured build inputs](RAYCAST_FINISH_SOURCES.csv)

Costs include the new native cache entry in the wall bucket; the former C
cache bookkeeping remains in the baseline's other bucket. Use total frame
times for comparisons rather than interpreting bucket movement as a gain.
The normal viewport hash remains
`3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`
on both CPUs (BMP offset `54+64*640*4`, length `288*640*4`).

Reproduce builds with `scripts/performance/profile_raycast_candidate.ps1 -Machine <cpu>
-Case accepted -CaptureSources -Root output/tests/raycast-finish -LogPrefix
raycast-finish-<cpu>` and run frozen benchmark/scene passes. Separate runner
executables permit simultaneous frozen benchmark and scene checks. The native
frame-math fixture checks 61,440 ready casts and 384 ordinary calls per CPU
across two shards; sine, every reciprocal denominator, zero/half fractions at
every delta, fraction boundaries, cached painters,
byte-cell visibility and all menu flags have focused tests. The existing
`scripts/test/test_raycast.ps1` includes these checks for future full runs.

Promote with `scripts/build/stage_raycast.ps1 -Machine all -CandidateRoot
output/tests/raycast-finish/accepted`. This copies COMs, matching frontend and
engine maps, both modules and RAYBENCH before refreshing managed SD images.
Run `scripts/test/test_raycast.ps1 -GuestOnly -Faults -Machine 6502,z80` and
`scripts/performance/report_raycast_finish.ps1`. Logs stay under `output/logs/raycast-finish*`.

Both `output/sd/6502/GAMES` and `output/sd/z80/GAMES` are ready. Copy the whole
matching folder, including the changed engine module and benchmark; no ROM or
SYSTEM.BIN update and no ZIP are needed. Leave COM3/COM4 at the root prompt
for a combined physical comparison when reproducing this selection. That
comparison now passes; the authorized polish/levels phase follows. No feature
expansion is included in this performance selection.
