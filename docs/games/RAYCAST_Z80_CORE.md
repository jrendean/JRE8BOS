# RAYCAST Z80 traversal, seams and cold reciprocal batch

2026-12-09. Follow-up to the installed [page-fill batch](RAYCAST_Z80_BATCH.md).
All three independently selectable experiments are retained after isolated
measurements and combined emulator validation. The user installed the combined folder; all eight COM4 trials pass and the board returns to root.

## Contracts and implementation

`RAYCAST_Z80_CAST_LOCAL=on`: the fused cast restores the existing X distance
after subtraction or exchanges the existing Y distance into HL, avoiding a
reload. A two-byte map pointer replaces the IY round trip at each visited cell;
the pointer is obtained afresh for every cast. Map contents remain live, signed
coordinate bounds remain checked, ties still select Y and the 32-step limit
remains. IY is left untouched rather than saved/reused. IX and the alternate
register bank retain their contracts; no callbacks or I/O are introduced.

`RAYCAST_Z80_SEAM_SPLIT=on`: choose full/sampled seam handling once per column
instead of checking the stable display mode at all eight joints. Both loops
retain the original quotient/remainder/error calculation, short-segment rule,
source-row parity and page crossing behavior. C and frozen raster oracles stay
independent. No lookup table, scratch RAM or approximation is needed here.

`RAYCAST_Z80_RECIP_TABLE=on`: a 608-byte immutable table stores the exact public
reciprocal for denominators 0..303, including zero's saturation. Larger inputs
retain the installed library divider. This targets cold camera-direction cache
misses without changing cache keys or retaining position/map-dependent results.
The portable C lookup is implemented and measured before the native lookup.
Every denominator is tested independently against division. The generated source
is reproducible with `scripts/build/generate_raycast_reciprocal.ps1`; it consumes COM
space, not frontend or engine BSS, and requires no module/API change.

Candidate sources, binaries/maps, SD images, make options and build-input hashes
are saved under `output/tests/raycast-z80-core`. Baseline artifacts are identical
to the preceding installed/physically validated selection. Its physical CSV is
preserved in `baseline/physical.csv`. Historical candidate measurements require
their saved artifacts; today's defaults do not reconstruct every intermediate.

## Measurements and validation

Mean fixed-render time per picture at emulated 10 MHz, two 32-picture trials:

| Frozen candidate | 40 | 40R |
| --- | ---: | ---: |
| Installed page-fill baseline | 172.29 ms | 154.86 ms |
| Portable C reciprocal table only | 167.30 ms | 149.87 ms |
| Native reciprocal table only | 166.62 ms | 149.19 ms |
| Local traversal state only | 171.84 ms | 154.41 ms |
| Split seam loops only | 170.73 ms | 153.57 ms |
| Selected combination | 164.60 ms | 147.44 ms |

The combined fixed-render gain is about 4.5%/4.8%. Most of the table gain comes
from avoiding division; native lookup adds about 0.4% over the portable lookup.
The finite paced 32-command sequence produces 20/22 pictures instead of 19/21,
with no drops and matching final pose/health. Mean total sequence times are
3470.87/3409.61 ms versus 3473.07/3434.30 ms. More pictures do not establish a
general input-latency gain. COM4 confirms 164.86/147.58 ms fixed render time, improvements of 4.5%/4.8%. Physical paced windows take 3481.24/3421.00 ms versus 3469.84/3425.04 ms, with one extra picture each. This is improved picture throughput, not a claim of shorter input latency. Selected fixed windows agree with the 10 MHz emulator within about 0.16%; UART timing includes host polling and scheduling uncertainty.

All nine scene maxima improve, approximately 3.7..13.5%. The 80-mode near-wall
three-turn maximum falls from 104.6 to 90.5 ms; the crowded actor maximum falls
from 249.9 to 234.4 ms. Normal 80-mode walking improves from 181.1 to 178.7 ms,
so the combined selection also benefits the warm-direction-cache sample.

Exhaustive portable/native reciprocal checks cover all 65536 inputs, including
table boundaries and divider fallback. Fused-model checks cover every angle,
boundary directions/fractions, multiple rooms, live door states and independent
raw-distance texture arithmetic. Frozen wall tests cover all heights/textures,
six colors, both modes, work-record preservation and output guards. Production
gameplay/audio/controls/cached restart/cancellation/cleanup and both module-fault
checks pass, as do all eight benchmark trials and three scene modes. The normal
viewport hash remains
`3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`.

COM sizes are 18340/18372 bytes for game/benchmark, 658 bytes more than baseline.
The game has 860 bytes before its initialized-image limit. Frontend BSS ends at
`$7D6F`, leaving 145 bytes below its gate; benchmark BSS ends at `$7D71`. Minimum
observed SP stays `$8185` in the full game and `$818E` in the benchmark. Both OVLs
and all 6502 game/module artifacts remain identical; engine BSS still ends at
`$2252` with 942 bytes free. No memory gate, ABI, quality or simulation-rate
change is included.

Early native experiments accidentally forwarded their flags only to the C
compiler. Those builds did not exercise the new native paths and are excluded
from the reported comparisons. Corrected cases use the `-active` suffix and
explicit `-Ca-D...` assembler flags. Linked `cast_map`, `fulljoint` and the
arithmetic leaf's `small` symbols prove the intended selections. The profiler
now checks those symbols for explicit experiment selections, and portable
fixtures accept separate `Z80AssemblerDefinitions` to exercise actual native
paths. The corrected exhaustive/model/raster fixtures all pass.

[Timing](RAYCAST_Z80_CORE_TIMING.csv), [scene maxima](RAYCAST_Z80_CORE_SCENES.csv),
[physical trials](RAYCAST_Z80_CORE_PHYSICAL.csv),
[artifact identities](RAYCAST_Z80_CORE_ARTIFACTS.csv) and
[selected source identities](RAYCAST_Z80_CORE_SOURCES.csv) record the evidence.
The already tested `combined-active` artifacts were promoted to root output
and staged without recompilation; root/staged identities match that snapshot.
Only the make defaults changed afterward to select its three explicit options.

## Reproduction and handoff

The three knobs above now default to `on`; setting one to `off` selects its
previous implementation. `RAYCAST_Z80_ARITHMETIC=c` selects the C reciprocal
implementation, including lookup when its table option is enabled. For new
isolated comparisons, explicitly turn off the other two knobs. Use the saved
images for historical timings, since they also record the then-current defaults.

Build with `make -o system_z80 app_z80_RAYCAST app_z80_RAYBENCH`, copy RAYBENCH.COM
to `output/sd/z80/GAMES`, then run `scripts/build/stage_raycast.ps1 -Machine z80`.
`scripts/test/test_raycast.ps1` includes the selected native paths and exact oracles;
`-GuestOnly -Faults -Machine z80` runs production gameplay and module failures.
The profile helper takes `-Root output/tests/raycast-z80-core
-LogPrefix raycast-z80-core`; use `-Frozen -Case combined-active -Scenarios`
for scene probes, or `-NoCost` for benchmark timing without phase attribution.
`scripts/performance/report_raycast_z80_core.ps1` verifies selected/staged identities and
regenerates the evidence CSVs; `-IncludePhysical` is for the later board result.

Copy `output/sd/z80/GAMES` to the Z80 SD card, including RAYCAST.COM and
RAYBENCH.COM, and leave COM4 at root for `scripts/performance/profile_raycast_boards.ps1
-Machine z80`. Preserve the resulting CSV/transcript under this batch's folder
before running any subsequent physical profile. No 6502 update or ZIP is needed.

Hardware handoff completed: the user installed GAMES and COM4 passed the automatic comparison. Frozen evidence is `output/tests/raycast-z80-core/selected-physical.{csv,txt}`. No further update is needed for this selection.
