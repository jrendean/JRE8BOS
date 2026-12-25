# RAYCAST column composition, turning and feedback

Historical batch: the user subsequently reported that it looks nice and performs
better on 65C02. The [equivalent-output speed follow-up](RAYCAST_SPEED.md) is the
current shipping build; measurements/hashes here identify the preceding build.

2026-12-08. User-selected items 1-3, delivered as one combined update. The user
reported that the preceding [native-helper batch](RAYCAST_NATIVE.md) looks better.
This update passes the bounded suites on both emulated CPUs; physical control
feel, visuals and sound for these new artifacts remain unaccepted.

## Behavior

- **Composition:** fill the wall once, then write its eight seams. Carry the
  panel-height remainder instead of multiplying/dividing at every seam. Sort
  and visit only projected visible actors. Pack wall color/texture into one
  cache byte, with zero height marking invalid columns. Dirty columns recast
  their wall geometry; unchanged columns remain untouched.
- **Turning:** 128 orientations, with K cycling sensitivity 1/2/3 independently
  of walking speed. These advance 2.8125/5.625/8.4375 degrees per sampled turn.
  Default 1 gives finer aim; 2 restores the preceding build's rate. Held controls
  retain the existing video-clock sampling and chronological queue. R retains
  session settings; a fresh/cached launch resets them.
- **Combat:** a hit flashes the sentinel's body for three simulation ticks and
  briefly staggers it. Its normal color returns when the flash expires. The
  latest hit is also latched until a completed rendered frame, so queued
  simulation cannot consume the entire visual pulse before it is shown. The
  damage banner adds `[^]`, `[>]`, `[v]` or `[<]`, relative to the view at impact,
  and clears the arrow when hurt feedback expires. A short impact-noise transient
  precedes the existing falling suit-damage tone on its separate feedback voice.
  Simultaneous weapon sound remains independent.

No new level, enemy attack windup or other encounter behavior was added. All
visible objects still compose into RAM before either column stripe reaches
VERA; combat feedback does not introduce a background-only foreground erase.

## Native leaf and memory

The C column builder was implemented and measured first. A private 65C02 RAM
leaf replaces it only on that CPU. Its checked five-byte C work record carries
height, color, texture and output pointer. It writes exactly 144 bytes, performs
no I/O/callbacks, and leaves the record unchanged. Z80 ships the C builder.
`RAYCAST_WALL=c` selects the retained C reference for experiments; constrained
release builds must still pass the stack/layout gates. `wall_reference.c` keeps
the former eight-fill raster as an independent oracle.

In the isolated 1,024-column workload, C takes 5,605,000 cycles and the 65C02
leaf 2,650,000, including common setup/checksum work. Both produce checksum 3467.
Z80 uses C in both selections and takes 7,803,000 cycles. These are emulator
results at 10 MHz, with 1,000-cycle completion sampling; they are not physical
timings or a claim about the entire frame.

To fit the new behavior, the immutable map uses four two-bit cells per byte,
decoded only at scene transitions, with its special materials restored afterward.
The mutable gameplay map is still 256 byte-addressed cells. Seventeen quarter-wave
sine samples generate all 128 directions, preserving the preceding 64 directions
exactly at even indices. Neither change adds SD reads during play. The checked
engine/menu API revision is now **4**; all three files must be replaced together.

The 65C02 frontend ends at `$7CD9`, leaving 551 bytes to the software-stack top,
including the required 512-byte reserve. Observed stack use is 189 bytes. Its
engine ends at `$25FB`, **five bytes** below the low-window limit. Z80 COM is
17,601 bytes, fixed BSS ends at `$7AB5`, and its observed stack minimum is `$8186`.
Its engine ends at `$21AA`. No linker window or boot-vector reservation was expanded.
The shipping compiler profile remains unchanged; enabling additional cc65
inlining increased size and was rejected.

## Measured game update

Fresh preceding binaries were built and saved under
`output/tests/raycast-feel/baseline`. All phases use the same scene, 80 rays,
10 MHz, disconnected IRQ inputs and compiler profiles. The timer begins after
the fixture observes the movement, then waits for its rendered update to finish;
it excludes serial delivery and the initial command-sample wait. It is not an
average FPS or input-to-photon measurement. [Raw cycles](RAYCAST_FEEL_FRAMES.csv).

| CPU | Preceding build | C composition/visible-list pass | RAM-column helper pass | Final with turning/feedback |
| --- | ---: | ---: | ---: | ---: |
| 65C02 | 319.3 ms | 242.3 ms | 201.3 ms | **205.5 ms** |
| Z80 | 475.8 ms | 378.4 ms | 350.5 ms | **357.3 ms** |

Final moving-update time falls about **36% / 25%** versus the preceding build.
The finer direction lookup adds some ray work; the larger composition savings
remain positive. At 40 rays the final controlled update is 165.9 / 287.1 ms.
Visual refresh is still much slower than the 10 Hz control sampling.

## Validation and evidence

- Both production compilers: all 128 sine values against an explicit independent
  table; 128 x 80 rays plus other rooms/fractions against frozen Q8 ray math;
  collision, wrap, fine-angle movement, projection and four damage directions;
  hit target/timer/stagger, combat, pickups, door and terminal states.
- Packed map compared cell-for-cell with the preceding revision-3 engine's
  frozen layout, then checked with the door open and after reset.
- Native and C wall builders: 13,728 combinations spanning every height 2..144,
  every texture and six colors covering the seam threshold and palette limits.
  Every output byte and both guard bytes match the former raster; the input
  record remains unchanged. Separate C-reference fixtures pass too.
- The complete initial viewport matches the preceding build byte-for-byte on
  each CPU, despite the changed HUD. [Viewport hashes](RAYCAST_FEEL_VIEWPORT.csv).
  First unchanged idle update still writes zero viewport bytes. Moving/shot
  traces show no transient gun/crosshair erase.
- Both actual guest suites check the visible hit pulse and fade, all four damage
  arrows and their expiry, a forced gameplay-timer expiry before hit composition,
  attack transient plus triangle tone and simultaneous
  shot, paused setting changes without scene repaint, turn sensitivity bounds,
  fine/coarse steps, sustained input/release, and the earlier full game lifecycle.
- Actor projection now checks VSYNC between actors. Before that checkpoint the
  Z80 40-ray stream missed the clock-observation gate. With it, observed/device
  frame totals, including the release/stability tail, match exactly in the
  tested streams: 191/191 on 65C02 at both
  detail settings; 190/190 and 191/191 on Z80. Two-second held turns yield 19-20
  nominal fine steps, maximum command queue 1 and no dropped commands.
- Both CPUs pass stack/layout gates, cached launches, palette/console/PSG
  restoration, setup cancellation, missing menu and corrupt engine recovery.

Reproduce the shipped suite with `make test_raycast_guest`. Additional focused
commands are `scripts/test/test_raycast_native.ps1 -Kernel wall` and the same command
with `-Reference`. Model/map/wall fixtures are included in `make test_raycast`.
The six-color native/C and C-only wall fixtures were also run directly after
their boundary coverage was expanded. Logs live in `output/logs/raycast-feel-*`;
the complete suite is `raycast-feel-final-test.log` and final profiles are
`raycast-feel-final-profile-<cpu>.log`. These tests reuse the existing emulator;
no emulator/device changes were made.

## Single combined handoff

[Shipping sizes/hashes](RAYCAST_FEEL_ARTIFACTS.csv) and
[source identities](RAYCAST_FEEL_SOURCES.csv) identify this batch. Both managed
emulator images contain it. The archives
`output/releases/RAYCAST-FEEL-6502-20261208.zip` and
`output/releases/RAYCAST-FEEL-z80-20261208.zip` each contain matching
GAMES/RAYCAST.COM, RAYENG.OVL and RAYMENU.OVL plus instructions/checksums.
No ROM, SYSTEM or adapter firmware replacement is needed.

During one play session per board: try K=1/2/3 while walking speed stays fixed,
shoot a sentinel to see the pulse/fade, take damage to see the arrow and hear
the impact/tone, then pause/resume and quit. Hardware timings have not been
measured. Actual guest captures: [65C02 hit](images/raycast-feel-6502-hit.png),
[damage](images/raycast-feel-6502-damage.png),
[Z80 hit](images/raycast-feel-z80-hit.png),
[damage](images/raycast-feel-z80-damage.png).
