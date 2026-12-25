# RAYCAST Z80 wall, coverage and arithmetic pass

2026-12-09. Follow-up to the [physical 40/40R benchmark](RAYCAST_BOARD_BENCH.md).
The user authorized the next optimization work. This batch targets measured Z80
render costs and retains the existing 10 Hz simulation, controls and modes.
The frontend/engine interface remains revision 8; both OVLs and the 6502 game
package are byte-identical to the preceding accepted build.

## Retained changes

The benchmark now supports read-only exclusive call profiling inside each
measured window. In the baseline's first 32-render 40-mode trial, wall composition
costs 13,962,128 cycles (about 22%) and transfer costs 13,593,600 (about 22%).
Foreground painting costs 6,539,072 cycles. These scopes cover the timed work
itself, unlike the earlier broader input/wait profiles.

Three candidates were measured incrementally and retained:

1. **Native wall fills and joints.** Unrolled direct stores replace seed/LDI
   copying: the block body takes 13 cycles per byte instead of 16 and avoids a
   redundant RAM read. Quotient, fractional remainder, accumulated error and
   joint count remain in registers across the eight texture joints. Heights at
   most 16 bypass the joint loop because no segment can reach its three-row
   threshold. Exact seam placement and sparse-row rules remain unchanged.
2. **Actor coverage.** Shared C preparation builds an 80-byte array of actor
   identity bits, one byte per column. The Z80 painter skips empty columns and
   nonintersecting actors before calculating their record addresses. Far-to-near
   order and current wall-depth rejection remain live. Coverage is rebuilt from
   all eight projected records after every preparation pass, including hidden
   or removed actors; render callbacks cannot mutate those records mid-frame.
   The C painter and frozen oracle remain independent of the acceleration data.
3. **Reciprocal ABI adapter.** A small Z80 fastcall leaf passes the constant
   dividend directly to the existing z88dk public `l0_divu_16_16x16` entry. It
   removes the C-to-stack-ABI argument adapter while retaining the established
   library division algorithm, zero saturation and denominator-256 shortcut.
   It preserves IX/IY. The earlier losing general assembly divider remains
   unselected. The new adapter is original glue calling the installed z88dk
   library; its register contract is documented by that library's integer math
   sources. No external game code/assets were copied.

Incremental emulated fixed-sequence time per completed render, 10 MHz, mean of
two trials of 32 renders:

| Selection | 40 | 40R |
| --- | ---: | ---: |
| Fresh baseline | 197.31 ms | 176.23 ms |
| Wall changes | 189.76 ms | 172.03 ms |
| Wall + coverage | 183.61 ms | 165.88 ms |
| Wall + coverage + ABI adapter | 182.24 ms | 164.51 ms |

In trial 0, wall cost falls to 11,572,856 cycles, foreground cost to 4,344,980,
and reciprocal cost from 3,480,732 to 3,046,844. Preparation rises from 2,632,910
to 2,885,504 because coverage has a construction cost. The aggregate gain
includes that cost. The transfer loop is unchanged.

## Physical before/after

The user copied the updated Z80 GAMES folder. COM4's directory lists the expected
17,435-byte RAYCAST and 17,467-byte RAYBENCH. The same automatic benchmark then
passes all eight trials and returns to the root prompt. Mean of two trials:

| Physical Z80 measurement | Before | Selected |
| --- | ---: | ---: |
| Fixed poses, 40, average per render | 197.7 ms | 182.2 ms |
| Fixed poses, 40R, average per render | 176.9 ms | 165.1 ms |
| Paced 40, completed pictures / 32 commands | 16 | 17 |
| Paced 40R, completed pictures / 32 commands | 18 | 19 |
| Paced 40, total elapsed | 3.445 s | 3.449 s |
| Paced 40R, total elapsed | 3.467 s | 3.447 s |
| Paced 40, completed pictures/second | 4.65 | 4.93 |
| Paced 40R, completed pictures/second | 5.19 | 5.51 |

Fixed-sequence work time improves about **7.8% in 40** and **6.7% in 40R** on
the board. Paced picture frequency improves about 6% while all trials consume
the same 32 commands, finish at the same pose/health and drop zero commands.
Movement/combat speed was not raised. Z80 remains below 10 completed pictures
per second in this scene; this does not close its performance work.

The measurement uses UART marker receipt with 5 ms host polling, marker
transmission overhead and host scheduling jitter. Two repeated multi-second
trials support the measured gain, not sub-millisecond precision or general FPS
claims. Physical 80 mode, other scenes and subjective presentation were not
timed by this comparison.

## Validation, size and limits

The changed wall and foreground leaves pass both full- and sampled-row frozen
raster fixtures, including all tested heights/textures/colors, clipped/odd span
endpoints, occlusion, source/work-record preservation and guards. Reciprocal
tests now cover **all 65,536 denominators** on both CPUs. The fused all-angle
ray/game fixture passes with the selected Z80 adapter.

The complete Z80 guest and missing/corrupt-module suites pass: all 80/40/40R held
streams release stably, drain queues and drop no steps; combat, actor removal,
hit expiry, attack/shot audio, damage direction, help/pause/mode transitions,
cached launch, cancellation, palette/PSG/console cleanup and transient foreground
checks pass. Normal initial viewport pixels match the preceding build. Benchmark
checks also require identical final full-mode images, exact decimated 40R rows,
untouched dark rows, no timed SD reads and cancellation/cleanup.

Open-room, near-wall and five-actor probes improve in each mode. For example,
the maximum of three 80-mode five-actor turns drops from 282.9 to 265.0 ms;
40R drops from 218.2 to 208.5 ms. These are sample maxima, not worst-case bounds.
The separate full guest's normal 80-mode walking sample is 197.5 ms at 10 MHz,
versus 212.9 ms in the preceding pass; its separate 40R sample is 154.7 ms.

Z80 COM grows from 17,335 to **17,435 bytes**. BSS end moves from `$7D0D` to
**`$7D5A`**, leaving 166 bytes below `$7E00`; the 80-byte coverage array and one
mask byte spend space while wall scratch shrinks by four bytes. RAYBENCH BSS ends
at `$7D5C`. The complete guest's minimum SP remains `$8185`; benchmark minimum
remains `$818E`. Engine end remains `$2153`. No memory gate, clock, IRQ, device
model, firmware or stack reserve was changed. The 6502 COM/OVLs remain identical,
so its prior acceptance is reused without another hardware update.

## Evidence and reproduction

[Incremental timings](RAYCAST_Z80_SPANS_TIMING.csv),
[exclusive phase costs](RAYCAST_Z80_SPANS_COST.csv),
[scene maxima](RAYCAST_Z80_SPANS_SCENES.csv),
[physical trials](RAYCAST_Z80_SPANS_PHYSICAL.csv),
[normal viewport hashes](RAYCAST_Z80_SPANS_VIEWPORT.csv),
[artifacts](RAYCAST_Z80_SPANS_ARTIFACTS.csv), and
[source identities](RAYCAST_Z80_SPANS_SOURCES.csv) identify the retained batch.
Baseline images/maps were saved under `output/tests/raycast-z80-next/baseline`
before editing; its physical records are copied from the original board run.
Older reports/CSV identities remain unchanged.

Build the app-only selection with
`make -o system_6502 -o system_z80 app_6502_RAYCAST app_z80_RAYCAST app_z80_RAYBENCH`,
copy `output/z80/RAYBENCH.COM` to `output/sd/z80/GAMES`, then run
`scripts/build/stage_raycast.ps1`. Handoff uses the staged GAMES folder, without ZIPs.
`RAYCAST_Z80_ARITHMETIC=c` selects the portable reciprocal for comparison;
`RAYCAST_FOREGROUND=c` retains the portable painter without coverage allocation.

`scripts/performance/profile_raycast_z80_next.ps1 -Case selected` builds in an isolated output
tree and profiles the selected benchmark. `-Case baseline -Frozen` uses the saved
baseline; `-Scenarios -Frozen` runs the corresponding normal game scene matrix.
Recorded intermediate cases are `wall`, `coverage` and `adapter`; the selected
production artifacts match `adapter`. The script cannot reconstruct historical
intermediates from today's source; their frozen images/maps remain necessary.

Focused logs are `output/logs/raycast-z80-next-{wall-fixture,foreground-fixture,
arithmetic-fixture,fused,guest}.log`. `scripts/test/test_raycast.ps1` incorporates the
selected fixtures; `-GuestOnly -Faults -Machine z80` runs the production guest.
Board validation uses `scripts/performance/profile_raycast_boards.ps1 -Machine z80` after
the user installs the staged folder. Frozen physical CSV/transcript are
`output/tests/raycast-z80-next/selected-physical.{csv,txt}`.
`scripts/performance/report_raycast_z80_next.ps1 -IncludePhysical` generates this batch's
evidence without overwriting the preceding board report.
