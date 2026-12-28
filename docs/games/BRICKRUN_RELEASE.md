# BRICKRUN release acceptance

On 2026-12-28 the owner reported that BRICKRUN "looks great and works on both
systems" after the 6502 and Z80 playtest handoff. This closes item 4 for the
[staged builds](BRICKRUN_MANIFEST.csv). The owner confirmed overall appearance
and operation. The five layouts and both restart paths have automated coverage.
The report did not specify individual levels reached or end screens seen.

## Board check

Use each CPU's own `output/sd/<cpu>/GAMES/BRICKRUN.COM`. Replace just that file
on each card, then run `GAMES/BRICKRUN` from the root. [Candidate hashes](BRICKRUN_MANIFEST.csv)
and [controls](BRICKRUN.md#play) identify the build. The game reads existing
GAMECFG preferences on launch.

1. Start Play. Serve with Space, left click or SNES A. Check serve direction,
   paddle control and any hesitation when moving during a brick hit. Compare
   6502 and Z80. Use P to pause and resume.
2. Play through the five boards. Note the first level where speed, gaps or
   repeated hits feel unfair or too easy. Watch for stale pixels near the rails
   and bricks and check score changes across 90 and 990. Serves alternate
   right/left by level. The vertical serve speed rises from 2.25 to 3.25
   pixels per step. Edge returns travel farther sideways than center hits.
3. Use Play Again after victory. Lose all three lives, then choose Play Again
   from Game Over. Both restarts should show level 1, three lives and zero score.
   Check that the session best survives. Quit with Q, confirm Yes and type at
   the shell. Check for lingering sound where the amplifier is fitted.

Report the board, level and what felt wrong if a check fails. A partial run
can establish where difficulty blocked progress. Record the last level reached
and the end screens actually seen on each board.

## Measured limits

The release gates measure work between frame-wait entries, subtracting wait
slack and counting input even when consumed inside the wait. At a simulated
10 MHz, the sampled target is 18 ms for any single removed brick and 50 ms
for combined input/contact bursts. A board change or end screen has a separate
1.8-second limit. The simulation consumes one latched deadline per step. A
forced 60 ms stall recovers with one step on each CPU. Heavy input can still
slow play. Physical timings and perceived difficulty require owner feedback.

| Work in ms | 6502 before | 6502 candidate | Z80 before | Z80 candidate |
| --- | ---: | ---: | ---: | ---: |
| Slowest of 40 isolated removals | 11.55 | 9.56 | 19.75 | 17.21 |
| Damaged brick, score 990 to 1000 | 14.66 | 11.44 | 26.11 | 21.26 |
| Input burst plus score carry | 35.53 | 32.32 | 46.85 | 42.09 |
| Input burst plus two brick rows | 42.12 | 36.42 | 57.99 | 49.92 |
| Level transition | 797.89 | 549.98 | 1916.13 | 1663.51 |

The slowest Z80 play sample has 767 cycles of headroom against 500,000.
Its input transactions alone consume 223,046 cycles. The 50 ms gate applies
to sampled work excluding wait. The complete measured interval includes another
3,800 cycles in this case. Sustained overload can cross multiple refreshes.
The [104 paired measurements](BRICKRUN_RELEASE_CYCLES.csv) retain both work
counts and the matching model/bitmap hashes against the pre-change build.

The packed renderer uses the SDK's existing safe DATA0 span fill for known
board geometry. It paints each brick row once, including its highlights and
shadows. Fixed rails supply the background half-byte at each outer edge after
the canvas clear. A bounded decimal conversion replaces repeated quotient and
remainder operations. The HUD submits only runs of changed digits. A trial
two-event cap gave the same burst transaction count under the tested VSYNC
phase, so the shipping loop keeps its four-event ceiling.

| Resource | 6502 | Z80 |
| --- | ---: | ---: |
| COM bytes before / candidate | 19,826 / 19,289 | 18,346 / 17,810 |
| BSS bytes | 530 | 319 |
| Allocation end, exclusive | $7A6B | $793F |
| Bytes before reserved stack | 661 | 1,729 |
| Sampled stack margin in reserved space | 466 | 572 |

The 6502 hardware stack sample uses 54 bytes total, 22 extra. The Z80 minimum
SP is $823C. Stack figures cover the observed guest cases. Both memory validators
pass. The score, physics and level data retain their previous behavior.

## Reproduction

Build the emulator core and both native game targets, then run these game checks
from the repository root. The budget harness writes five serve screenshots per
CPU under `output/tests/brickrun-board-<cpu>-<level>.bmp`.
The served ball stays parked for 400,000 cycles before capture so a complete
scanout includes the last HUD line. Each of the five BMP pairs matches byte
for byte across CPUs. The controls guest measures 60 steps in one simulated
second on each CPU. Contact samples take 16.8 ms. At both 80 and 100 mouse
reports per second the moving-ball samples complete 59 steps per second on
each CPU, drain the backlog and reach the expected final paddle position.

```powershell
./scripts/test/test_brickrun.ps1 -Guest
./scripts/performance/profile_brickrun.ps1 -Label playtest
```

The budget harness forces the final contact of each layout and checks the
resulting board pixels, boundaries, level progression, victory, game over and
restart state. The separate model bot plays all five boards without injected
contacts. It wins in 32,354 steps with 2,460 points, 242 contacts, three lives
and hash 32403. The shorter replay ends at hash 20327. The host and both guest
compiler fixtures agree. A bot that tracks the ball does not rate difficulty.

Keep the board checklist for reproducing future gameplay issues.
