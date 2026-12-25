# RAYCAST Z80 actor preparation and bounded row transfers

2026-12-09. Continued immediately after the
[core batch](RAYCAST_Z80_CORE.md) passed on COM4: 164.86/147.58 ms fixed render
time, 20/22 paced pictures, no drops and root return. This next combination is
installed and validated on COM4 after the user copied the staged GAMES folder.
Both OVLs and the 6502 files remain unchanged.

## Retained work

Actor preparation uses two immutable 113-byte body/chest tables for heights
0..112. Radius follows the exact identity `floor(floor(h/3)/4)=floor(h/12)`.
Independent wide/division checks cover every entry. Hidden records clear only
height: that field owns visibility, and every field of a visible record is
assigned before use. Old/new record comparison still detects disappearance and
appearance; invalidation, draw-order and coverage readers already check height.
Unused hidden geometry remains stable instead of clearing thirteen bytes per
actor. No game-state or projected-record ABI change is included.

Partial transfers use the union of the old and new centered wall bands, capped
at an **80-source-row band limit**. The original actor/flash invalidation zeros
old height; those columns always take the full transfer path. Fresh frames also
transfer full columns. For an eligible column, sky/floor outside both bands are
identical, and static opaque gun/aim pixels there remain identical. RAM still
contains the fully composed 144-row column before any transfer. All ray counts,
resolution, seams, colors and actor occlusion remain exact.

Shared C clips row spans, handles odd starts in 40R, computes both VERA port
addresses/increments and restores the packet's full-column address constants.
A three-byte source/count record feeds a native raw paired-write leaf. The leaf
shares the existing full/even eight-pair blocks instead of duplicating them,
saving **104 code bytes**, at the cost of one jump per nonempty group batch.
It preserves IX/IY and the alternate bank and performs no callbacks. DATA1
capture/restoration and CTRL ownership remain shared C policy.

## Measurements and rejected choices

Mean fixed-render milliseconds/picture at emulated 10 MHz:

| Frozen candidate | 40 | 40R |
| --- | ---: | ---: |
| Installed core baseline | 164.60 | 147.44 |
| Shape tables only | 163.58 | 146.42 |
| Tables + unrestricted partial transfer, duplicated blocks | 163.75 | 148.95 |
| Unrestricted shared transport only | 164.81 | 150.01 |
| Tables + shared transport, 112-row band limit | 163.62 | 148.08 |
| Tables + shared transport, 80-row band limit | 163.96 | 146.80 |
| Tables + visibility-only reset, full transport | 163.30 | 146.14 |
| Selected combination, 80-row limit | 163.68 | 146.52 |

Unrestricted transfers and the 112-row limit lose on 40R and are not selected.
The 80-row limit keeps both modes faster than the installed baseline. It costs
about 0.38 ms/picture in this spawn benchmark versus actor preparation alone,
but benefits open scenes where wall bands are shorter. Selected open-room maxima
fall from 181.5/151.2/132.9 to 174.1/144.7/130.4 ms in 80/40/40R: about 4.1%,
4.3% and 1.9%. Crowded scenes improve modestly. Near-wall maxima are essentially
unchanged (90.5 to 90.6, 65.2 to 65.1, and 63.0 to 63.0 ms); this is not an
across-every-scene improvement claim.

The selected fixed-render gain is about 0.6% in both 40 and 40R. Paced trials
retain 20/22 pictures for 32 commands and zero drops. Mean finite sequence times
are 3452.15/3395.57 ms versus 3470.87/3409.61 ms. Normal 80-mode walking falls
from 178.7 to 177.8 ms; the measured walking transfer remains 23040 bytes because
its bands are not eligible. No general input-latency claim follows from these
workload measurements. COM4 confirms 163.50/146.84 ms fixed render time versus
164.86/147.58 ms, gains of about 0.8%/0.5%. Paced picture counts remain 20/22,
with zero drops and matching final pose/health. All eight physical trials pass
and the board returns to root. Selected fixed windows agree with the 10 MHz
emulator within about 0.23%, including UART polling/scheduling uncertainty.

The portable C transport remains an independent reference, not the selected
game backend. It passes exact write tests but is too slow in the full benchmark:
the first paced 40 trial renders eight pictures and drops four commands. That
candidate is explicitly rejected. In the standalone transfer fixture, C/native
take 23,772,000/2,429,000 cycles for 52,548 full-mode writes and
13,390,000/2,056,000 cycles for 26,230 half-mode writes. These are transport
fixture costs, not whole-game speedup ratios.

## Validation and budgets

The transport fixture exercises every length 0..144, all byte-sized count inputs,
row clipping, odd/even starts, zero/out-of-range calls, interleaved full columns,
source page crossings, exact write addresses/data/order and all 128 KiB of VRAM.
Both C and native paths pass, including DATA1 restoration. Native raw source
and register preservation are also checked in the actual game.

A host-only oracle snapshots the already composed full RAM column at raw
transport entry and checks both complete VRAM stripes on return, including rows
outside the chosen span. It also checks unchanged source bytes, IX/IY and the
alternate bank. The selected benchmark checks 17,760 columns, production gameplay
7,954, and the three scene runs another 3,992. This does not alter target memory,
instructions, device models or cycle counts.

All actor-height checks, full Z80 gameplay/audio/control/restart/cleanup,
cancellation, missing-menu/corrupt-engine tests, eight benchmark trials and
three scene modes pass. The normal viewport hash remains
`3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`.
Minimum SP remains `$8185` in the game and `$818E` in the benchmark.

Game/benchmark COM sizes are 19062/19094 bytes, 722 bytes above the installed
core build, leaving **138/106 bytes** before the initialized-image limit.
Frontend BSS ends at `$7D72` (142 bytes below its gate); benchmark ends at
`$7D74`. The extra three bytes belong to the span record. Engine BSS still ends
at `$2252` with 942 bytes free. No memory limit or stack reserve was expanded.
Further frontend additions require code recovery or moving suitable immutable
work into the existing auxiliary window first.

[Timing](RAYCAST_Z80_ROWS_TIMING.csv), [scene maxima](RAYCAST_Z80_ROWS_SCENES.csv),
[transport costs](RAYCAST_Z80_ROWS_TRANSPORT.csv),
[column equivalence](RAYCAST_Z80_ROWS_EQUIVALENCE.csv),
[physical trials](RAYCAST_Z80_ROWS_PHYSICAL.csv),
[rejected C benchmark](RAYCAST_Z80_ROWS_REJECTED.csv),
[artifact identities](RAYCAST_Z80_ROWS_ARTIFACTS.csv) and
[source identities](RAYCAST_Z80_ROWS_SOURCES.csv) preserve evidence. Frozen
cases live under `output/tests/raycast-z80-rows`; `baseline/physical.csv` is the
installed core board result. The incomplete `rows-c` run is excluded from the
accepted timing table; its diagnostic log records the overload failure.

## Reproduction and handoff

Defaults now select `RAYCAST_Z80_SHAPES=on`, `RAYCAST_Z80_ACTOR_LIVE=on`,
`RAYCAST_Z80_ROWS=on` and `RAYCAST_Z80_ROW_LIMIT=80`. `off` retains the former
path; `RAYCAST_Z80_ROWS=c` chooses the slow portable reference. For new isolated
experiments, explicitly disable the other knobs. Historical measurements use
their saved binaries/maps/options; today's defaults do not recreate every case.
Both table generators and the reference transport remain in source.

The tested `selected` artifacts were promoted to root output and staged;
root/staged hashes match that snapshot. Build with
`make -o system_z80 app_z80_RAYCAST app_z80_RAYBENCH`, copy RAYBENCH.COM into
`output/sd/z80/GAMES`, then run `scripts/build/stage_raycast.ps1 -Machine z80`.
`scripts/test/test_raycast.ps1` includes shape and native/reference row fixtures;
`-GuestOnly -Faults -Machine z80` runs production checks. Use the profile helper
with `-Root output/tests/raycast-z80-rows -LogPrefix raycast-z80-rows`; frozen
`selected` scene/benchmark runs retain the existing read-only column oracle.
`scripts/performance/report_raycast_z80_rows.ps1` verifies identities and regenerates CSVs.

Copy `output/sd/z80/GAMES`, including RAYCAST.COM and RAYBENCH.COM, to the Z80 SD
card and leave COM4 at root for the automatic physical comparison. No 6502 update
or ZIP is needed.

That handoff is complete. Frozen physical evidence is
`output/tests/raycast-z80-rows/selected-physical.{csv,txt}`; regenerate its CSV
with `scripts/performance/report_raycast_z80_rows.ps1 -IncludePhysical`. No further SD update
is needed for this selection.
