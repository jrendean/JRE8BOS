# RAYCAST Z80 exact height and ray-math pass

2026-12-09. Continued optimization after the
[address/pacing batch](RAYCAST_Z80_ADDRESS.md), with one combined SD handoff.
The user installed the tested Z80 GAMES folder and the board comparison passes.
6502 files and both OVLs remain unchanged; the frontend/module interface is
still revision 8. No visual approximation or simulation-rate change is included.

## Retained implementation

**Exact wall height:** wall rendering only needs the reciprocal clamped to
2..144. Distances through 455, including zero's saturating reciprocal, always
produce height 144; distances from 21846 onward always produce 2. The selected
native helper bypasses division in these ranges and keeps a three-byte exact
last-distance/height cache for the remaining range. Its zero-initialized key is
outside that range, so it needs no validity byte. Only the pure height result is
cached: hit distance, texture, material and foreground occlusion remain live.
Game/aim calculations retain the full-precision reciprocal.

The portable `wall_height.c` reference was implemented and measured first, with
bounded-only and memo variants. The Z80 leaf then implements the same C interface.
It returns the same value for every 16-bit input and across repeated/interleaved
calls, including mode/world changes. Logical source height remains 144 in 40R,
so the cache contract is identical across modes.

**Initial ray distances:** the native fraction multiply now accumulates from
the multiplier's low bits, adding and halving a 17-bit value in carry:HL. Eight
steps give the exact final integer floor. RRA's inserted high bits are not
consumed within those eight steps. Zero and half-cell fractions have exact
shortcuts; two steps per branch reduce loop overhead. DE and IX/IY remain intact,
and there are no callbacks or I/O. The arithmetic is checked against an
independent unsigned long-product oracle, not a copy of the new algorithm.

**Texture multiplication:** magnitudes below 256 use an eight-bit multiplier
shift; the existing full-width path remains for larger axes. This modest extra
win costs no RAM and retains the exact low product, including raw-distance
texture behavior before the hit-distance clamp.

## Measurements

Mean fixed-sequence render time per picture at emulated 10 MHz:

| Frozen candidate | 40 | 40R |
| --- | ---: | ---: |
| Fresh preceding baseline | 177.31 ms | 159.53 ms |
| C bounded height | 177.10 ms | 159.33 ms |
| C memo height | 177.15 ms | 159.37 ms |
| Native memo height | 176.96 ms | 159.18 ms |
| Height + fraction changes | 174.87 ms | 157.08 ms |
| Selected, including texture multiply | 174.72 ms | 156.94 ms |

The cold-turn sequence is only about 1.5% faster overall. Walking and nearby
walls benefit more. The complete guest's 80-mode walking sample improves from
192.7 to 183.5 ms; its separate 40R sample improves from 149.7 to 144.9 ms.
The maximum of three 80-mode near-wall turns falls from 114.8 to 104.9 ms.
Every recorded open-room, near-wall and five-actor maximum improves in all three
modes. These are controlled samples, not worst-case gameplay bounds.

The dedicated [walk/turn records](RAYCAST_Z80_HEIGHT_WALK.csv) compare baseline
with the fraction-stage candidate immediately before the final tiny texture
change. The full guest and final scene records cover the selected production
build. Costs of the new height helper have their own exclusive profile bucket;
old inline clamp work remains in the baseline's broader scope. Whole-window
timings, rather than reciprocal scope totals alone, determine the selection.

## Physical board comparison and pacing limits

The installed directory lists RAYCAST at 17,607 bytes and RAYBENCH at 17,639.
COM4 completes all eight prescribed trials, matches final pose/health, drops
zero commands and returns to the root prompt. Mean of two repetitions:

| Physical Z80 measurement | Before | Selected |
| --- | ---: | ---: |
| Fixed poses, 40, average per render | 177.2 ms | 174.5 ms |
| Fixed poses, 40R, average per render | 159.4 ms | 156.9 ms |
| Paced 40, pictures / 32 commands | 18 | 19 |
| Paced 40R, pictures / 32 commands | 20 | 21 |
| Paced 40, total elapsed | 3.393 s | 3.495 s |
| Paced 40R, total elapsed | 3.391 s | 3.474 s |
| Paced 40, completed pictures/second | 5.31 | 5.44 |
| Paced 40R, completed pictures/second | 5.90 | 6.04 |

Fixed-work render time improves about **1.5%**, and paced picture frequency
about **2–3%**. The finite turn sequence takes longer because it contains another
completed picture. This is not a general input-latency improvement claim.
Physical timing uses UART line receipt with 5 ms polling plus transmission and
host scheduling uncertainty. Multi-second repetitions support the aggregate
comparison; they are not exact hardware cycles or display scanout measurements.

To investigate the endpoint effect, an optional read-only emulator trace follows
the first 32 sampler entries, model applications and completed-frame stores.
It measures when a completed picture includes each sampled command's cumulative
effect. Coalesced commands do not each receive their own intermediate picture.
It excludes adapter transmission and scanout and does not modify the target.
In this fixed stream at 10 MHz:

| Sample start to completed picture | Before | Selected |
| --- | ---: | ---: |
| 40, mean / maximum | 263.9 / 356.9 ms | 265.3 / 345.6 ms |
| 40R, mean / maximum | 237.6 / 314.7 ms | 237.0 / 324.5 ms |

The mixed latency changes reinforce keeping work time, picture frequency and
endpoint latency separate. Original 10 Hz sampling and complete-frame policy
are retained. Subjective smoothness and other scenes remain separate checks.

## Validation and memory

The C/native height fixtures cover all 65,536 denominators in forward/reverse
order, repeated keys and bound interleaves. The fused Z80 model additionally
checks 330,496 fraction cases and 2,882 product cases against independent long
multiplication, plus the existing all-angle, fractional-position, tiny/zero-axis,
tie-order, map/door and raw-texture ray/game cases. Native test adapters call the
actual production leaves; exported test aliases add no target instructions.

The complete Z80 guest/fault suites pass: all modes retain stable held release,
drained queues and zero drops; combat, actor removal, hit lifetime, shot/attacked
audio, feedback, settings, help/pause, cached launch, cancellation, module failures
and palette/PSG/console cleanup pass. Normal viewport hashes match the baseline.
The benchmark retains full/half image equivalence and no timed SD reads.

COM grows by 48 bytes to 17,607. The exact cache adds three BSS bytes, moving its
end from `$7D6A` to `$7D6D`, leaving **147 bytes** below `$7E00`. RAYBENCH ends at
`$7D6F`; full-game minimum SP remains `$8185`, benchmark minimum `$818E`.
The engine still ends at `$2153`. No clock, IRQ, device model, memory gate,
stack reserve, firmware, ROM or SYSTEM changes are involved. The 6502 package
is byte-identical, so its prior acceptance is reused.

## Evidence and reproduction

[Incremental timings](RAYCAST_Z80_HEIGHT_TIMING.csv),
[phase costs](RAYCAST_Z80_HEIGHT_COST.csv),
[final scene maxima](RAYCAST_Z80_HEIGHT_SCENES.csv),
[walk samples](RAYCAST_Z80_HEIGHT_WALK.csv),
[presentation trace](RAYCAST_Z80_HEIGHT_PRESENT.csv),
[physical trials](RAYCAST_Z80_HEIGHT_PHYSICAL.csv),
[viewport hashes](RAYCAST_Z80_HEIGHT_VIEWPORT.csv),
[artifact identities](RAYCAST_Z80_HEIGHT_ARTIFACTS.csv) and
[source identities](RAYCAST_Z80_HEIGHT_SOURCES.csv) identify this batch.

Baseline images/maps/physical CSV were saved under
`output/tests/raycast-z80-height/baseline` before editing. Frozen candidates are
`bounded`, `memo`, `native`, `fraction` and selected `product`. Exact historical
measurements require their saved images/maps; today's sources do not reconstruct
every intermediate automatically. Older CSV evidence is retained.

Build with
`make -o system_6502 -o system_z80 app_6502_RAYCAST app_z80_RAYCAST app_z80_RAYBENCH`,
copy RAYBENCH to the staged Z80 GAMES directory, then run
`scripts/build/stage_raycast.ps1`. The user already copied the combined GAMES folder;
no further update is required for this selection. Handoff uses folders, not ZIPs.
`RAYCAST_Z80_HEIGHT=reference` restores the old inline calculation; `bounded`
and `memo` select the portable C variants, and `native` is selected by default.

Use `scripts/performance/profile_raycast_z80_next.ps1` with
`-Root output/tests/raycast-z80-height -LogPrefix raycast-z80-height` and the
corresponding `-Case`; `-Frozen -Scenarios` runs recorded scene cases. Optional
`JRE8BOS_RAYCAST_BENCH_LATENCY=1` enables the host presentation trace.
`scripts/test/test_raycast.ps1` includes the new exhaustive height and fraction/product
checks; `-GuestOnly -Faults -Machine z80` runs production gameplay/fault checks.
The board uses `scripts/performance/profile_raycast_boards.ps1 -Machine z80` after installation.
Frozen physical CSV/transcript are
`output/tests/raycast-z80-height/selected-physical.{csv,txt}`;
`scripts/performance/report_raycast_z80_height.ps1 -IncludePhysical` generates the evidence.
