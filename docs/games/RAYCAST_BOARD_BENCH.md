# RAYCAST physical mode benchmark

For the separate bitmap versus VERA tile experiment use [RAYBENCH2](RAYBENCH2.md).

2026-12-09. The user reported that revision 8 works on both boards, Z80 is
substantially slower, and 40R might feel slower than 40. This bounded diagnostic
compares the same scene and scripted work in both modes, separating render cost
from the existing 10 Hz simulation pacing. It does not change normal gameplay.

## Method

`RAYBENCH.COM` compiles the same renderer, native helpers, world model, HUD
updates and input sampler as the selected revision-8 game. Its separate entry
point replaces the interactive main loop and omits title/help/menu loading.
Each trial resets the original spawn scene, clears the display, initializes the
HUD/minimap and warms the renderer. Setup, SD reads and the mode-entry clear are
outside the measurement. The two phases each use order **40, 40R, 40R, 40**:

- **Fixed poses:** 32 completed render calls. Angle is
  `96 + ((sample + 1) & 7)` and Y is
  `3200 - (((sample + 1) & 3) * 32)` at X=1920. Enemies/items stay at their reset
  state, and simulation is disabled. Both modes render the same poses.
- **Paced held turn:** place RIGHT in the retained SNES input state, then use
  the production video-clock sampler and bounded command queue to consume
  exactly 32 simulation commands. Commands update the real model/HUD; commands
  waiting during a render can be combined into the next picture. This bypasses
  physical adapter transmission and measures neither adapter nor input-to-scanout
  latency. Audio is muted, and walking/fire are disabled by the chosen input.

The paced driver follows the game's eight-command batch limit and video wait,
but is a diagnostic entry point, not the complete interactive loop. Counts of
commands and completed renders must be considered together. A shorter total
time for 32 logical commands alone does not mean more pictures were displayed.
Each phase finishes at a checked pose and health, with zero dropped commands.

Serial-only `RB BEGIN` / `RB END` markers bracket work; `RB DATA` reports frame,
command, observed video, drop, angle and health counts afterwards. The existing
bounded UART debug writer leaves the VERA console/display state untouched.
There are no serial prints inside the work loop. On real boards the host uses
a stopwatch between receipt of complete marker lines, without assuming a CPU
clock rate. The interval includes several milliseconds of marker transmission,
5 ms polling quantization and unbounded host scheduling jitter. Two repetitions
and multi-second windows reduce their impact; results are approximate wall time,
not hardware cycle-counter measurements or scanout latency.

## Evidence and validation

Run `scripts/test/test_raycast_board_bench.ps1` to build both diagnostics, check memory
gates, copy `RAYBENCH.COM` into each staged GAMES folder, refresh emulator images,
and test the full sequence. No ordinary system build includes this optional app.
The 6502 frontend ends at `$7CCB`, preserving the `$7D00` gate; observed software
stack use is 282 bytes. Z80 BSS ends at `$7D0F`, below `$7E00`, and observed SP
stays at or above `$818E`. The same low-window engine gates apply.

Both emulator sequences pass. They require eight ordered records, exactly 32
fixed-pose renders or 32 paced commands, correct final poses/health, zero drops,
no timed SD reads, and valid stacks. Final 40R even rows match the corresponding
40-mode image byte for byte, odd rows remain `$11`, and the repeated full-mode
image matches. Q during work and Ctrl-C during setup restore the console,
palette, DATA1 and silent PSG state. The normal RAYCAST COM and both OVLs were
rebuilt on both CPUs and remain byte-identical to the accepted revision-8
snapshots, so the previous full game suite remains applicable.

At emulated 10 MHz, mean of two trials per mode:

| Phase | 6502 / 40 | 6502 / 40R | Z80 / 40 | Z80 / 40R |
| --- | ---: | ---: | ---: | ---: |
| Fixed poses, 32 renders | 2.851 s | 2.606 s | 6.314 s | 5.639 s |
| Fixed poses, average per render | 89.10 ms | 81.43 ms | 197.31 ms | 176.23 ms |
| Paced, 32 commands | 3.304 s | 3.294 s | 3.442 s | 3.465 s |
| Paced, completed renders | 32 | 32 | 16 | 18 |

The emulator predicts a render benefit that is mostly hidden by pacing on
6502. Z80's 40R paced trial takes slightly longer overall while completing more
pictures. The physical results below show the same pattern in this scene.

[Emulator records](RAYCAST_BOARD_EMULATOR.csv),
[artifact identities](RAYCAST_BOARD_ARTIFACTS.csv), and
[source identities](RAYCAST_BOARD_SOURCES.csv) identify this diagnostic.
Logs live under `output/logs/raycast-board-*`.

## Measured boards

The user installed both staged folders. Both checked runs completed on COM3
(6502) and COM4 (Z80), then returned to root prompts. Mean of two trials per
mode, measured by host stopwatch at 38400 baud:

| Phase | 6502 / 40 | 6502 / 40R | Z80 / 40 | Z80 / 40R |
| --- | ---: | ---: | ---: | ---: |
| Fixed poses, 32 renders | 2.851 s | 2.603 s | 6.325 s | 5.662 s |
| Fixed poses, average per render | 89.1 ms | 81.3 ms | 197.7 ms | 176.9 ms |
| Paced, 32 commands | 3.312 s | 3.287 s | 3.445 s | 3.467 s |
| Paced, completed renders | 32 | 32 | 16 | 18 |
| Paced, completed renders per second | 9.66 | 9.73 | 4.65 | 5.19 |

[All physical trials](RAYCAST_BOARD_PHYSICAL.csv) retain counts, observed video
ticks and the timing method. All sixteen trials complete their 32 prescribed
steps with zero drops, matching final poses and health. Repeated fixed-pose
windows differ by under 13 ms within a mode; marker/host uncertainty still
precludes treating these as exact cycle or display measurements.

40R reduces fixed-sequence render time about **8.7% on 6502** and **10.5% on
Z80**. Z80 takes about **2.2 times** as long per render as 6502 in this sample.
Measured render windows are within about 0.4% of the 10 MHz emulator prediction;
this is agreement for this workload, not an independent clock measurement or
general certification of emulator/device timings.

On 6502 both modes already render quickly enough for nearly all 10 Hz input
steps to receive their own picture. Faster composition therefore has little
effect on the paced trial. Z80 remains below that rate: 40 completes 16 pictures,
40R completes 18 over the same 32 turn commands. The 40R command sequence takes
about 23 ms longer overall while delivering more pictures, illustrating why
total turn duration and rendering throughput need separate measurements.
This is consistent with a small or ambiguous perceived benefit; it does not
settle subjective smoothness, progressive drawing or scanline preference.

The next performance investigation should focus on Z80 render cost and command/
presentation pacing, using these two phases to check whether a change improves
work time, picture frequency, or both. This diagnostic introduces no pacing or
movement/combat retuning. Physical 80-mode timing, other scenes, real adapter
latency, heard audio and scanout remain outside this comparison.

## Physical run and handoff

The user copies `output/sd/6502/GAMES` and `output/sd/z80/GAMES` to the matching
SD cards, including `RAYBENCH.COM` and matching `RAYENG.OVL`. Normal RAYCAST remains
available. There is no release/ZIP, firmware, ROM, SYSTEM or adapter update.

With both boards at root shell prompts and controls untouched, run
`scripts/performance/profile_raycast_boards.ps1` (COM3=6502, COM4=Z80, 38400 8N1). It checks
the installed benchmark size, launches `GAMES/RAYBENCH`, validates marker/work
records, writes UART wall times to `output/logs/raycast-board-physical.csv`, and
requires completion plus a root prompt. Failure/cancellation is never accepted
as a completed timing run. Raw transcripts retain the installed directory listing
and every result. `-Machine 6502` or `-Machine z80` selects one board.

`scripts/performance/report_raycast_boards.ps1 -IncludePhysical` publishes both completed
physical runs and emulator/source/artifact evidence. Heard audio and user
preference for scanlines are separate from this muted diagnostic.
