# RAYBENCH2: bitmap and tile comparison

Run `GAMES/RAYBNCH2` from the root shell on either CPU. The eight-letter
name fits the FAT 8.3 command format. Use that CPU's staged
`GAMES/RAYBNCH2.COM` and matching `GAMES/RAYENG.OVL`. No ROM update is needed.
Leave the controls alone during the timed turn. Q or Ctrl-C cancels the run.

The last screen shows two copies of the same center crop at their original
scale. **A (left)** uses the classic bitmap. **B (right)** uses tile walls
and bitmap detail. The comparison stays up for about six seconds and then
returns to the shell. Take a photo during that hold if you want a record.
The serial markers retain the original RAYBENCH protocol.

- **64 poses** adds the video ticks consumed by two 32-picture runs. Lower
  is faster. Tick rounding can hide small differences.
- **64 turns** adds the completed pictures during two 32-command held turns.
  Higher is smoother. Both drivers keep the same 10 Hz game sampler. The
  6502 can finish all 64 pictures in either mode, even when B costs less.
  Use the host's elapsed cycles or UART timing for frames per second.

## Measured at 10 MHz in the board emulators

| CPU | Fixed view A / B (ms) | Render time saved | Turn frames A / B | Turn rate A / B (FPS) |
| --- | ---: | ---: | ---: | ---: |
| 6502 | 76.91 / 65.17 | 15.3% | 64 / 64 | 9.74 / 9.80 |
| Z80 | 144.61 / 124.87 | 13.7% | 46 / 56 | 6.73 / 8.25 |

The tile path gives the 6502 more time before the next command. The Z80
shows ten more pictures in the same 64-command workload. Its average draw
still takes longer than a 100 ms update. The 6502 used 282 bytes of software
stack and the lowest measured Z80 SP was $818C. All eight trials per CPU
completed with zero dropped steps.

## Physical boards

Both boards completed all eight trials and returned to the root prompt.
The 6502 used COM3 and the Z80 used COM4 at 38,400 baud. Neither dropped a
command. Every fixed trial ended at angle 96 with 100 health. Every held turn
ended at angle 0 with 100 health. [All 16 hardware trials](RAYBENCH2_PHYSICAL.csv)

| CPU | Bitmap / tile ms per fixed frame | Time saved | Turn frames A / B | Turn FPS A / B |
| --- | ---: | ---: | ---: | ---: |
| 6502 | 77.04 / 64.68 | 16.0% | 64 / 64 | 9.73 / 9.79 |
| Z80 | 144.76 / 124.98 | 13.7% | 46 / 56 | 6.69 / 8.26 |

The physical and emulated runs completed the same number of turn frames
in each mode. Every fixed-pose mean was within 1% of the emulator.
On the Z80, the 23.5% increase in turn FPS merits a gameplay trial. On the
6502, the extra render time available per update makes the visual tradeoff
less attractive at the current 10 Hz command rate.

Times span UART begin/end line receipt, including host scheduling and 5 ms
polling. Fixed time uses the total elapsed milliseconds for 64 completed frames
divided by 64. Turn FPS uses the total pictures shown divided by the combined
elapsed seconds for both held turns.

| 6502 | Z80 |
| --- | --- |
| ![6502 paired preview](images/raybench2-6502.png) | ![Z80 paired preview](images/raybench2-z80.png) |

## Zone tests

Run `scripts/test/test_raycast_board_bench.ps1 -Scenes` for an emulator-only
sweep of the staged diagnostic. [Scene measurements](RAYBENCH2_SCENES.csv)
include two passes of each mode, eight angles per view, on all three maps.
The host selects a level at game start and injects camera and actor positions
before projection. The engine decodes its own walls and door. Simulation
is frozen. The harness measures from foreground preparation to the completed
frame counter, verifies sampled wall colours against A and compares all
bitmap fallback pixels. Identical close views result where the same geometry
is visible. These figures isolate drawing cost and exclude the paced game.

Hallways, close walls and a locked doorway save roughly 9 to 21% across both
boards. Five close sentinels leave only 2.8% of cells available for tiles.
That costs about 1.7% extra on 6502 and 2.5% on Z80. The experiment supports
an optional mode, especially for exploration on Z80. Preserve the bitmap
default for fine detail and enemy-heavy scenes.

## Gameplay

Choose **40T** in RAYCAST with three V presses from the initial 80-ray
setting. The game shares the tile renderer with the diagnostic. Each CPU
uses its own attribute writer. Changing modes while paused defers the
viewport redraw until resume. Help hides the tile layer and the game
rebuilds it on return.

These are 10 MHz emulator measurements of the playable game. The table
uses the slowest of three single-step turns in each controlled scene, in
milliseconds from the observed camera change to the completed frame.
These small samples include foreground work and the game loop. They
do not bound every possible pose. The five-actor scene uses normal combat
positions, whereas the zone stress test above nearly fills the screen.

| CPU | Scene | 40 (ms) | 40T (ms) | Time saved |
| --- | --- | ---: | ---: | ---: |
| 6502 | Open | 55.7 | 45.4 | 18.5% |
| 6502 | Near wall | 29.1 | 27.7 | 4.8% |
| 6502 | Five actors | 101.7 | 95.7 | 5.9% |
| Z80 | Open | 103.3 | 85.0 | 17.7% |
| Z80 | Near wall | 52.5 | 50.5 | 3.8% |
| Z80 | Five actors | 193.8 | 183.7 | 5.2% |

During a two-second held turn in the full guest test, the 6502 displayed
9.90 frames/s in 40 and 9.97 in 40T. Both are close to the 10 Hz simulation
rate. The Z80 delivered 5.98 and 7.21 frames/s respectively. Neither guest
dropped a simulation step. The guest's PLAY lines count intervals between
the first and last completed picture during the input window. At 10 MHz,
frames/s = intervals ? 10,000,000 / cycles. Treat this short run as an
indication of pacing. The fixed camera comparisons are easier to repeat.

With a staged game and matching emulator images, run

    ./scripts/performance/profile_raycast_inventory.ps1 -Snapshot -Scenarios -Tiles -Case selected

The logs under `output/logs/raycast-inventory-selected-*` contain each
sample (SCENE) and the maximum (TAIL) in 10 MHz cycles.

### Playable build on the boards

On 2026-12-29 both boards passed two launches of the game from commit
521600a at 38,400 baud. The serial test verified all three files against
the staged SD folders with CRC32, sent the three V presses for 40T,
opened and closed Help, turned, cycled back to 80 and retried. Q and
Ctrl-C each returned to the games prompt. Both boards ended at the root
prompt. Run `./scripts/test/test_raycast_serial.ps1 -CheckStaged` to repeat.

| CPU | Port | RAYCAST.COM | RAYENG.OVL | RAYMENU.OVL | Q to prompt (ms) | Ctrl-C to prompt (ms) |
| --- | --- | --- | --- | --- | ---: | ---: |
| 6502 | COM3 | B4F64834 | D9309820 | 5A7B65A6 | 1600 | 1332 |
| z80 | COM4 | F179E948 | 26CD1B99 | 77A0BB35 | 2550 | 1783 |

In the physical play comparison the player reported little perceptible
speed difference between 40 and 40T and found the walls harder to read in
40T. Prefer bitmap 40 for reduced ray count. Keep 40T available for comparison.

In the diagnostic's saved 640 by 480 bitmap and tile captures on each CPU,
the vertical line at x=110 across the viewport (y=64..351, step 2) has
17 colour transitions in the bitmap and seven in the tile view. The tile
sampler can miss narrow seams entirely or expand one row to four. This
example illustrates the loss of depth cues at one pose.

## Pattern experiment

The X16 Wolf3D shareware folder contains compiled programs and separate
wall, ray and distance resources. A 320-byte VERA address increment in the
binary is consistent with writing a bitmap column. The files alone do not
establish the inner loop. This experiment uses original RAYCAST wall data
and a generated VERA font. It requires no Wolf3D files.

Compare these completed 40-ray views at the same pose. The viewport pixels
match across CPUs for each mode. The earlier captures sampled the last
scanned frame, which could contain part of a turn. The emulator harness now
exports live VRAM at the completed draw marker without advancing either CPU.

| Bitmap 40 | Split tile 40T | Pattern tiles |
| --- | --- | --- |
| ![Original wall seams](images/raypatterns-bitmap.png) | ![Coarse split rows](images/raypatterns-split.png) | ![Thin seams and edges](images/raypatterns-glyph.png) |

The split tile samples just two rows per cell. The experiment loads 256
one-bit 8x8 glyphs at $5000..$57FF once on mode entry. Each bit of the glyph
number selects a whole row. The native writers send the glyph number and ink
pair through VERA's two strided ports. For two-colour cells the result is
exact. If a wall, a seam and the ceiling share a cell, the first colour and
the last differing colour win. Actor and weapon columns still use the bitmap.

Across 96 poses per CPU (three zones, four views, eight angles), the test
decoded each opaque tile from VRAM against its bitmap counterpart. One
sample represents eight identical horizontal wall pixels on a ray. Of
712,800 row samples on each CPU, the split rule gave 42,162 mismatches
(5.92%) and the glyphs gave 666 (0.093%). The oracle also checks every
transparent stripe against the underlying bitmap. This measures sampled
colour fidelity, separate from perceived clarity on a physical display.

| CPU | Fixed bitmap / glyph (ms) | Turn frames bitmap / glyph | Turn FPS bitmap / glyph |
| --- | ---: | ---: | ---: |
| 6502 | 76.92 / 71.36 | 64 / 64 | 9.77 / 9.79 |
| Z80 | 143.99 / 137.84 | 46 / 50 | 6.82 / 7.29 |

At 10 MHz the Z80 gained four pictures over 64 turn commands. The 6502
already completed one picture per command. The split tile control produced
56 pictures on Z80. The new path spends time encoding all eight rows and
writing two bytes per cell. Across the three zones, hall render time fell
9.9% on 6502 and 5.7% on Z80. With five nearby actors, only 2.8% of cells
used the overlay and render time rose 2.1% and 3.0% respectively. Keep
the pattern variant in the diagnostic while investigating cheaper column
encoding. The default game and plain RAYBNCH2 use their original renderers.

After a normal system and game build, run these from the repository root.
The pattern build uses isolated files in `output/tests/raypatterns/`. The
second command reuses the first build and reports per-zone detail and timing.

```powershell
./scripts/test/test_raycast_board_bench.ps1 -Patterns
./scripts/test/test_raycast_board_bench.ps1 -Patterns -Scenes -SkipBuild
```

## Workload and tradeoff

The standalone build reuses the [board benchmark](RAYCAST_BOARD_BENCH.md),
game engine, camera, cached ray traversal, wall composer, object projection,
foreground, controls, clock, column transfers and native kernels. Both paths
use 40 rays, the same 320 by 144 viewport and ABBA order in each phase.
The trials use the same 32 camera poses and the same held-turn commands.
Both omit the dynamic HUD/minimap and muted effects driver to make room for
the comparison. Clear, setup, SD access, warmup, labels, serial reports and
the split view sit outside the timed intervals. Compare A and B within
this build. The original RAYBENCH still tests 40 against 40R.

A writes packed 4-bit bitmap columns, retaining the board-specific dirty
region optimizations. B overlays a VERA 64 by 32, 1-bit text map at
`$4000..$4FFF` with a single 8 by 8 glyph at `$5000..$5007`.
The glyph selects foreground for four rows and background for four.
Its two palette indices come from rows 1 and 5 of the original eight-row
wall slice. A native routine writes the 18 attributes of one wall ray
through DATA0 with stride 128. The map index stays zero. An all-tile wall
view would need only 720 attribute bytes after setup. Actual traffic varies
with dirty regions and the amount of foreground.

Stripes intersecting projected actors or the weapon use the original bitmap
on both paths, even for partly hidden actors. Index zero in both nibbles
makes those tiles transparent. This keeps the gun, pickups and enemies sharp.
The cost is visible in the four-pixel vertical steps on wall edges and the
loss of thin seams. This is an experimental detail tradeoff, not a new
default for RAYCAST.

## Reproduce

With normal system, emulator and SD builds present, use PowerShell at the
repository root.

```powershell
./scripts/test/test_raycast_board_bench.ps1 -Tiles
```

This builds the optional `make raybench2` targets, checks both memory maps,
stages the SD folders, refreshes emulator images and boots both guests at
10 MHz. The guest checks trial order, camera, health, command count, dropped
commands, timed SD reads, sampled ink against the classic bitmap, transparent
regions, stack reserve, layer restoration, cancellation and relaunch.
The Z80 harness additionally compares native stripes with its independent
compositor. The untimed comparison draws a bitmap stripe a second time when
both panels need the same foreground.

See `output/tests/raybench2/` for trial and summary CSVs and PNGs of each
full-width view and the split screen. The summary uses total cycles divided by
the 10 MHz emulated clock. It divides the two 32-frame fixed-pose runs by
64 and uses total frames divided by elapsed seconds for the paced trials.

After copying the staged files and booting both boards at their root prompts,
run `./scripts/performance/profile_raycast_boards.ps1 -Tiles` with exclusive
serial access. Hardware timing uses UART receipt timestamps, with separate
logs and CSV output under `output/logs/raybench2-*-physical.*`.
