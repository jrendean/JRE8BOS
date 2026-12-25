# RAYCAST combined CPU optimization pass

2026-12-10. Code, emulator validation and staging are complete on both supported
CPUs. The combined hardware comparison now passes on COM3/COM4. The user requested that
assembly organization and cross-CPU trials finish before another SD handoff.
All candidates attempted in this pass are classified below; memory-limited
experiments were not installed or run on physical boards.

Before this pass, COM4 validated the [foreground/cast setup selection](RAYCAST_Z80_SETUP.md)
at 157.25/140.88 ms per fixed picture in 40/40R, with 21/23 paced pictures,
zero drops and root return. That result was frozen before further work. Further
hardware measurements were deferred until both final SD cards were updated.

## Physical acceptance

Both boards pass all eight automatic trials, with 32 commands per trial, matching
final pose/health, zero drops and root-prompt return. Fixed-picture means:

| CPU | Mode | Emulator ms | Board ms | Board difference |
| --- | --- | ---: | ---: | ---: |
| 65C02 / COM3 | 40 | 85.366 | 85.572 | +0.24% |
| 65C02 / COM3 | 40R | 76.518 | 76.082 | -0.57% |
| Z80 / COM4 | 40 | 148.045 | 148.010 | -0.02% |
| Z80 / COM4 | 40R | 131.568 | 131.578 | +0.01% |

Z80 improves 5.9%/6.6% against its preceding physically measured selection.
6502 retains 32/32 paced pictures. Z80 completes 23/25 on the boards versus
22/25 in the emulator; this discrete paced-count difference remains recorded
separately from fixed work. The close fixed windows support the unchanged
10 MHz profiles for this workload; they do not establish general device
accuracy or end-to-end input latency. UART receipt includes 5 ms polling,
marker transmission and host scheduling uncertainty.

[Physical trials](RAYCAST_PORTABLE_PHYSICAL.csv) and frozen UART evidence are
under `output/tests/raycast-portable/accepted-physical.csv` and
`accepted-6502-physical.txt` / `accepted-z80-physical.txt`. No further SD update
or repeat is pending for this selection.

## Selected behavior and measurements

Exact wall pixels, simulation timing, controls, quality modes and restoration
contracts are retained. ROMs, firmware, IRQ routing and emulator models/clocks
are unchanged. Both overlays remain byte-identical to their respective controls.

Controlled emulator fixed-picture means at 10 MHz, two trials per mode:

| CPU | Mode | Control ms | Selected ms | Less render work |
| --- | --- | ---: | ---: | ---: |
| 65C02 | 40 | 89.095 | 85.366 | 4.2% |
| 65C02 | 40R | 81.433 | 76.518 | 6.0% |
| Z80 | 40 | 156.910 | 148.045 | 5.6% |
| Z80 | 40R | 140.574 | 131.568 | 6.4% |

These are work times, not guaranteed FPS or end-to-end input latency. The 6502
retains 32/32 paced pictures; Z80 completes 22/25 instead of 21/23, with the same
32 commands, matching final pose/health and zero drops. Sequence duration and
command-to-picture completion remain separate measurements.

All nine scene maxima improve on each CPU. Open/near-wall 80-column probes fall
from 102.7/56.3 to 79.5/46.0 ms on 6502 and from 164.9/84.2 to 136.3/76.2 ms
on Z80. The largest changes are from skipping visually identical wall redraws;
these scene improvements are not general worst-case gameplay guarantees.

The 6502 control was freshly built with the original feature choices and the
same installed toolchain. Its hash differs from the older physical-card binary;
the percentage above is an emulator before/after result. The Z80 control is the
frozen, physically accepted setup selection. Installed artifacts are preserved
under `output/tests/raycast-portable/installed`; neither baseline is rebuilt
from today's defaults to regenerate historical evidence.

## Portable changes and CPU-specific choices

The wall renderer distinguishes texture 0/8 from all other textures. Its cache
now uses that exact appearance key instead of treating every texture number as
different. Frozen raster tests prove equivalence at every height and texture,
including half mode. This avoids unnecessary wall/VERA work on both CPUs.

Both address-port packets are constructed in shared C. Constant register/CTRL
fields remain unchanged; mutable addresses and increments are assigned or reset
before use. This removes repeated constant initialization and is safe for cached
COM launches. The packet transport was ported to 6502 using unindexed MMIO stores.
Status reads/acknowledgements are raw platform helpers; tests, masks, timing and
audio policy remain C. Native 6502 status writes remove the C parameter-copy
prologue; its simple C status read already emits the same absolute load.

On 6502, the renderer selects its stable frame angle once, as on Z80. Ready rays
still observe live fractions and map changes. The ordinary API remains available
to independent tests/callers. Native height handling skips division through
distance 455, then caches one exact distance/height result. It adds three cache
bytes. The compact color table preserves the original fallback for every material
byte and recovers code space. Paired product steps and an exact zero shortcut
improve camera products; all 65,792 magnitude/camera pairs pass. A two-sample
40R writer plus the height memo wins over the four-sample writer overall.

On Z80, reduced-detail adjacent columns reuse RAM wall composition only after
the preceding even column was actually painted. Actor coverage blocks reuse.
The helper also permits columns 36/38, where the odd compositor overwrites every
old static foreground pixel; 40/42/44 remain blocked. A frame-local tag disables
reuse in 80 mode or stationary frames and cannot validate a skipped even column.
The C renderer owns lifetime/mode decisions. The source remains immutable during
transport, and independent complete-column recomposition checks every draw.

Z80 also retains native center-out ordering, simpler count-register setup and
a static renderer column byte. It adopts the 6502 adapter's existing idea of
caching sine/cosine magnitudes once per angle, saving repeated native setup work.
This costs four bytes. The color table was slower on Z80, so its branch path is
retained. Copying an optimization to another CPU is not assumed to be a win.

## Assembly organization

Coupled helpers are grouped by responsibility:

- `raycast_fill_z80.asm`: dense and sampled RAM spans used by both compositors.
- `raycast_columns_z80.asm`: full and partial paired transports. Partial code
  is conditional, so full-only builds omit it.
- `raycast_render_support_z80.asm`: ordering, coverage and reuse eligibility,
  each independently enabled for native/reference comparisons.
- `raycast_arithmetic_6502.s`: reciprocal and optional exact height handling.
- `vera_registers_6502.s`: optional raw status and register-packet transports.

Independent math/compositor backends and shared SDK services retain their own
boundaries. Grouping is organizational, not a speed claim. Order-only linking
explicitly verifies that coverage/reuse routines are absent. Dense/even span
and complete/partial transport fixtures pass after consolidation.

## Dispositions and memory limits

| Trial | Disposition |
| --- | --- |
| Portable appearance key | Retained on both CPUs; small fixed-window cost is outweighed by scene/redraw gains. |
| Fixed status + packet transport | Retained on both; C policy and references retained. |
| Frame angle, exact height memo, paired/zero camera products | Retained 6502 ports after numeric and performance checks. |
| Native color table | Retained on 6502; branch path kept on Z80. |
| Wall reuse, native support, angle magnitudes | Retained on Z80. |
| Separate inactive-mode renderer branch | Rejected: more code and slower measured work. |
| Wider Z80 fills | Correct, but about 0.8%/0.2% slower in fixed 40/40R and 62 bytes larger; removed. |
| Full 6502 wall-reuse port | Rejected before execution: exceeds the 512-byte stack gate by 332 bytes. |
| Eight-sample 6502 writer | Faster/correct in isolation, but full game exceeds the memory gate by 20 bytes; not staged. |
| Four-sample 6502 writer | Fits; two samples plus the exact height memo gives better combined results. |

The earlier quarter-fraction experiment is recorded in the
[setup pass](RAYCAST_Z80_SETUP.md); it was removed for scene regressions and code cost.

6502 game/benchmark sizes are **19264/19225 bytes**, with RAM ends **7CFF/7CE5**
hex. The game leaves one byte before the configured 512-byte software-stack
reserve. Observed game/benchmark stack use is 189/282 bytes, within that reserve.
Z80 sizes are **19091/19123 bytes**, leaving **109/77 bytes** before its
initialized-image limit. BSS ends are **7D67/7D69**, with observed stack minima
**8185/818E**. Engine headroom remains 5 bytes on 6502 and 942 on Z80.

These limits close the larger direct ports in this pass. More code/data will
need space recovery or a separate architecture change. Quality reduction,
simulation retuning, stack borrowing and new interrupt/device behavior were
not used to obtain these gains.

## Validation and reproduction

Both selected builds pass full gameplay, held input/release, strafing,
doors/keys/health, combat/end states, distinct attacked audio plus simultaneous
shot, cached restart, setup cancellation and both module-failure cleanup cases.
Both native frame-ray shards pass all angles/rooms, warm caches, live fractions
and map changes, plus ordinary API calls. Height tests cover all 65,536 inputs
forward/reverse with repeats and interleaved bounds. Material tests cover all
256 bytes; wall-key raster tests cover all heights/textures in full/half modes.
Register/transport tests check guards, source preservation, page crossings,
unindexed MMIO behavior, ordering and DATA1 restoration.

Z80 production checks 7,205 complete column returns against both frozen C rasters
and VRAM/source/register invariants; its benchmark checks another 18,604.
The common normal viewport SHA256 remains
`3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`
on both CPUs, matching each control.

Evidence: [timings](RAYCAST_PORTABLE_TIMING.csv), [scenes](RAYCAST_PORTABLE_SCENES.csv),
[exclusive costs](RAYCAST_PORTABLE_COST.csv), [artifacts](RAYCAST_PORTABLE_ARTIFACTS.csv),
[captured source identities](RAYCAST_PORTABLE_SOURCES.csv),
[rejected memory trials](RAYCAST_PORTABLE_REJECTED.csv).
Frozen candidates and exact accepted build inputs/source copies live under
`output/tests/raycast-portable`; earlier Z80-only variants remain under
`output/tests/raycast-z80-pairs`. Full logs use `raycast-portable-*`;
production acceptance is `output/logs/raycast-portable-selected-guest.log`.

Make defaults now choose the retained CPU-specific paths. Experiments retain
reference selectors (`RAYCAST_WALL_STYLE=full`, per-CPU color choices, generic
clock/direct setup, reference height/frame/product choices, and disabled Z80
wall reuse). Coupled native paths require their documented cache/arithmetic
backends. Failed larger ports and slower wide fills are not shipping options.
Historical comparisons use their frozen inputs and explicit options.

Build with `make -o system_6502 -o system_z80 app_6502_RAYCAST app_6502_RAYBENCH app_z80_RAYCAST app_z80_RAYBENCH`.
Copy each RAYBENCH.COM into its matching `output/sd/<cpu>/GAMES`, then run
`scripts/build/stage_raycast.ps1 -Machine all`. Selected artifacts were promoted from
the passing `accepted` snapshots. The shared profiler is
`scripts/performance/profile_raycast_candidate.ps1 -Machine <cpu>`; the older Z80 entrypoint
is a thin wrapper. `scripts/performance/report_raycast_portable.ps1` checks staged identities
and captured source hashes. `scripts/test/test_raycast.ps1` maintains the focused
checks; `-GuestOnly -Faults -Machine 6502,z80` exercises production.

## Completed hardware handoff

The user copied both matching GAMES folders, including RAYCAST.COM and
RAYBENCH.COM. `scripts/performance/profile_raycast_boards.ps1 -Machine 6502,z80` completed
and its CSV/UART logs were frozen before further measurements. Generate the
physical evidence with `scripts/performance/report_raycast_portable.ps1 -IncludePhysical`.
No ROM/firmware update or ZIP was required. Both boards were left at root.
