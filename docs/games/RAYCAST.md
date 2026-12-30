# BOS BREACH / RAYCAST

Started 2026-12-07. Build an original small corridor shooter for both current
10 MHz boards, beginning with an emulator-visible raycaster. This is not a port
of Doom, and uses no Doom code, WADs, names or artwork.

The user reports the prototype functioning on both boards and the foreground
redraw follow-up looking better (2026-12-08). The combined follow-up adds a
keycard/door/health route, title/help screens, clocked controls, a distinct attack
sound and measured private native helpers. The user reports that build looks
better. The next combined update improves column composition, adds independent
fine turning and brief hit/directional damage feedback. The user reports that it
looks nice and performs better on 65C02. The latest equivalent-output performance
pass improves both CPUs further. The user still reports slow Z80 performance;
the next combined batch adds native foreground/projection, fused Z80 casts and
four-byte 65C02 transfers. The user reports hardware improvement on Z80 and almost
playable performance on 65C02. The next selected batch adds fused 65C02 casting,
angle-only reuse, paired VERA transport and unrolled wall fills. The user reports
that it is looking good and selected faster turning, center-first drawing and
optional responsive scanlines. See [current measurements and handoff](RAYCAST_RESPONSIVE.md).

## Delivery order

1. Native RAYCAST.COM: integer grid DDA, perspective-correct wall distances,
   side shading, collision, keyboard/serial/SNES movement, protected graphics
   session and cancellation. Capture actual guest output in the existing emulator.
2. Original procedural wall textures, readable HUD, weapon and depth-tested
   enemies. Keep a small deterministic model separate from device/render code.
3. Complete a bounded game loop: shooting, enemy damage/health, exit objective,
   pause, restart, win/loss, nonblocking sound and visible settings.
4. Both-compiler model checks and both-CPU guest checks: sustained controls,
   movement, wall occlusion, cancellation, palette recovery, cached relaunch,
   memory reserve and measured rendering cost. Updated-build visual acceptance
   on hardware stays open.

All four software slices are implemented and covered by the bounded emulator
checks below. The 45-minute visual milestone was reached with real guest
screenshots; hardware and release work remain separate.

## Precomputed bitmap walls

| Bitmap 40 | Precompiled seams and stronger face shading |
| --- | --- |
| ![Baseline passage](images/wall40-bitmap.png) | ![Wall plan passage](images/wall40-plan.png) |

The comparison holds the angle, weapon, actors, 40 rays and all 144 rows
constant. The B path separates face orientations by two palette levels on
normal walls, uses a compiled material/side/distance lookup, and outlines
the bottom of walls at least 17 rows high. This gives depth cues while
keeping wall seams at their original row instead of rounding them to tiles.

In the game, press **V once** from startup for bitmap **40** or twice for
**40R**. These two views share the new face shading and wall joints. 40R
still leaves alternate scanlines dark. The starting 80-ray view and the
40T text overlay keep their previous wall styles. The comparison images
above were taken in zone 1 at the same angle on the two emulated CPUs.

### What the game precomputes

Static data replaces the repeated projection work for wall courses. The game
still casts the live map, resolves doors and composes actors each frame.
For height h, each course is either floor(h/8) rows or one row taller. The
remainder h mod 8 determines exactly which courses get that extra row.
Eight one-byte masks encode all of these sequences. For instance, remainder
four has mask 0x55, alternating ordinary and taller courses. Both native
painters shift those bits into the carry flag and add the extra row directly.
A 24-byte colour table resolves the material, face direction and far shading.

Below 17 rows, walls are too small for a visible seam. Heights 17..23 use
the original sparse seam test. Responsive 40R paints only the visible even
rows, including the new floor outline when it falls on one of those rows.
The lookup bytes and assembly live in RAYCAST.COM. No runtime file loading,
new overlay, ROM change or Wolf3D data is needed.

### Full lookup diagnostic

The reference plan stores 128 heights (17 through 144) by eight seam positions
as 1,024 bytes of constant data. Shorter walls have no course tall enough
for a joint. The fixture checks all 1,024 entries against an independent
integer error accumulator on both targets, including the 17..23 transition.
The Z80 guest also compares the resulting walls after foreground composition.

The source material for this experiment was the X16 Wolf3D folder supplied
by the player. Its separate wall, distance and ray files suggest splitting
static data from the inner loop. This project derives the table from its
own projection formula and requires no external game files.

Run the isolated diagnostic after the normal system/game build:

```powershell
./scripts/test/test_raycast_board_bench.ps1 -WallPlans
./scripts/test/test_raycast_board_bench.ps1 -WallPlans -Scenes -SkipBuild
```

The full diagnostic keeps the HUD, minimap and sampler. The fixed A/B/B/A
runs render 32 poses per trial. At 10 MHz the two-pass means were:

| CPU | Classic 40 | Precompiled 40 | Time saved | Held-turn pictures over 64 commands |
| --- | ---: | ---: | ---: | ---: |
| 6502 | 75.88 ms | 74.17 ms | 2.25% | 64 to 64 |
| Z80 | 144.72 ms | 140.58 ms | 2.87% | 46 to 48 |

The figures include the diagnostic selector, lighting changes and extra
sill writes. The table alone needs more space than the 6502 game has free.
A trial link with the full game and the selector overran RAM by 301 bytes
before the 512-byte stack reserve. The Z80 trial linked at 19,027 bytes.

### Compact diagnostic and game checks

The shipping lookup uses 8 bytes for seam placement versus 1,024 for the
full prototype. Including the code and colours, the 6502 game ends at
$7C95 (107 bytes before the $7D00 gate); the measured software stack used
189 bytes. The Z80 COM is 18,089 bytes, the BSS head is $7D78 and the
lowest observed SP is $8181. Neither board needs additional RAM.

| CPU | Original bitmap 40 | Packed plan 40 | Fixed time saved | Held-turn pictures |
| --- | ---: | ---: | ---: | ---: |
| 6502 | 75.89 ms | 74.72 ms | 1.54% | 64 to 64 |
| Z80 | 144.73 ms | 141.34 ms | 2.34% | 46 to 48 |

These are 10 MHz emulator results, including the A/B switch on both paths.
The elapsed-time changes are small. The clearer lighting is the main reason
for selecting the packed version. Both playable guests passed the 40/40R
even-row comparison, campaign, audio, mode changes, cancellation and cached
launch tests. The native wall fixture checks guarded output for every height
2..144, both row modes, 16 texture keys and six ink values on each CPU.

```powershell
./scripts/test/test_raycast_board_bench.ps1 -Packed
./scripts/test/test_raycast_board_bench.ps1 -Packed -Scenes -SkipBuild
```

Across the three zones, each scene averages 24 poses. Times in milliseconds
show classic 40 followed by the packed version.

| CPU | Hall | Near wall | Door | Five actors |
| --- | ---: | ---: | ---: | ---: |
| 6502 | 50.66 / 50.22 | 30.09 / 30.29 | 38.14 / 38.09 | 93.52 / 91.46 |
| Z80 | 96.34 / 94.82 | 57.07 / 56.81 | 72.47 / 71.67 | 184.29 / 178.84 |

The isolated captures under `output/tests/wallpacked/` include bitmap and
plan views for each CPU and zone. The scene report under that directory
lists milliseconds per picture. At a near wall on the 6502 the extra ink
cost about 0.20 ms. The 6502 held turn already reached the 10 Hz command
limit. The Z80 completed one additional picture on each 32-command turn.
These timings are emulator measurements. The installed boards still need
a display check in motion.

## Design and budgets

- Portable C, existing app SDK, no OS ABI or emulator device changes.
- 16x16 bounded map; Q8 positions/directions; 128 orientation steps; 80 rays.
- 320x240 packed 4bpp bitmap at $10000..$195FF, original 16-color palette.
  Preserve console map, font, cursor and all unowned VRAM.
- A moving camera affects the entire view. Only that view is redrawn; stationary
  views and unchanged HUD regions remain untouched. Simulation samples controls
  at 10 Hz; slow rendering drains a bounded chronological command queue.
- Poll input between groups of rays, never per pixel. One retained consumer,
  bounded work per checkpoint, immediate cooperative abort. Shared session owns
  restoration. No mouse input support claim until sensitivity and stream tests.
- C game rules with measured private assembly leaves behind C APIs. The C
  references remain selectable. DDA is a standard grid traversal algorithm,
  implemented here; no external code or assets have been incorporated.

## Build and play

`make raycast` builds both CPUs, stages their three matching game files and refreshes
both managed emulator images. On a fresh checkout, stage the base systems first
with `make 6502` / `make z80`. Normal complete builds include this game too.
No ROM, SYSTEM, BASIC or adapter firmware change is required for an existing
matching system. Install **RAYCAST.COM, RAYENG.OVL and RAYMENU.OVL together** in
GAMES, using the package for that CPU. The checked private modules are loaded
only at title/help/play transitions; gameplay does not read SD.

Launch `emulator/run.ps1 -Machine 6502` (or `z80`), then run `GAMES/RAYCAST`.
The root shell searches OS/UTILS; for bare-name cached launches, use `CD GAMES`
then `RAYCAST`. Choose Start Game, Help or Quit on the title screen. The Help
screen shows the objectives, keyboard and controller layout and settings.
During play the lower panel shows health, kills, keycard, the current objective,
a Help shortcut and the minimap. Recover the blue keycard, use it at
the security door, clear five two-hit sentinels and return to the southeast floor
sector beside the gold exit wall. Green medkits restore 25 health, capped at 100;
full-health kits remain available. The minimap shows the player in white.
The blaster has unlimited ammunition and a three-simulation-step cooldown.

The [three-zone campaign](RAYCAST_CAMPAIGN.md) uses different routes and cover
in each zone. Press X on pad 1 or R on the keyboard after a clear to advance.
After zone 3 the same controls restart at zone 1. After defeat they retry the
current zone. Release X after opening a door and press it again at the prompt.
During live play R restarts the current zone and X operates the door.

| Action | Keyboard / serial | SNES port 1 |
| --- | --- | --- |
| Walk | W/S or up/down | Up/down |
| Turn | A/D or left/right | Left/right |
| Fire | Space; held adapter Space | A/B, including held |
| Strafe | Z/X | L/R |
| Use door | E/Enter | X (press) |
| Move selection | Up/down or W/S | D-pad up/down |
| Select / return from Help | Space/Enter | A/B |
| Help/back | H | Y |
| Pause/resume | P | Start |
| Exit | Q/Escape/Ctrl-C | Select |
| Retry / next zone / new campaign | R | X at result prompt |
| Sound on/off | M | Keyboard/serial only |
| Walk speed 1..3 | [ / ] | Keyboard/serial only |
| Turn sensitivity 1..3 | K cycles fine/normal/fast | Keyboard/serial only |
| Detail 80 / 40 / 40R / 40T | V cycles modes | Keyboard/serial only |
| Automatic rotating view | T | Keyboard/serial only |

The HUD groups each key with its value. `[` lowers walking speed and `]`
raises it (SPD, 1..3). `K` cycles turning sensitivity (TURN, 1..3).
Walking speed, turning sensitivity, detail and sound are session settings.
40 and 40R use [directional shading and a floor outline](#precomputed-bitmap-walls).
40R combines 40 rays with 72 sampled viewport rows and dark alternate scanlines;
the HUD/minimap stay at full resolution. V cycles 80 -> 40 -> 40R -> 40T -> 80.
80 and 40 retain full vertical detail. In 40T, the second VERA layer draws
walls in 8-pixel strips with a colour sample every four rows. The weapon
and rays containing actors use the detailed bitmap. Expect coarser wall
edges, particularly at long range. Try 40 and 40T from the same position
with the same turn speed. [Gameplay measurements](RAYBENCH2.md#gameplay)

Each launch starts at walking speed 1, fine turning 1, 80 rays and sound on;
R retains these settings while retrying or advancing a zone. Fine turning advances
2.8125 degrees per sampled turn; K selects 5.625 (the earlier rate) or 8.4375.
No private settings file format is introduced. Mouse left-button fire is accepted
through shared retained input; mouse look is not implemented.

## Architecture and ownership

`model.c` owns the map and line of sight; `game.c` owns enemies, pickups, combat,
projection and terminal states. The checked low-RAM `engine.c` module exports
these through one C API. `menu.c` supplies title/help/static HUD labels in a
replacing module. `geometry.c` owns frontend ray setup and movement; `control.c`
owns retained input and scheduling; `audio.c` owns finite PSG effects.
`raycast.c` owns rendering, scene transitions and the SDK lease.
The original metal panels and geometric robots are procedural, with no outside
code or artwork requiring another license.

The bitmap uses $10000..$195FF and palette entries 0..15. No new sprite images
are allocated. The lease protects the remaining palette, font, console map and
cursor. Exit, cancellation and setup failure stop owned PSG sound and restore
text. Shared buffer/fill/address C interfaces have private measured CPU leaves;
6502 MMIO stores remain absolute unindexed. Register policy stays in shared C.
The native selection, C fallbacks and rejected experiments are documented in
[RAYCAST_NATIVE](RAYCAST_NATIVE.md).

Only changed columns are painted; a stationary camera reuses ray results.
Actors are projected once per update and sorted far-to-near. Their old/new
bounds are invalidated when projected geometry changes, or camera motion changes
occlusion. Wall, depth-tested robots, weapon/flash and crosshair are composed in
the existing 144-byte RAM column before either byte stripe is written to VERA.
Wall composition uses one fill and eight sparse seams; tested private CPU
RAM leaves implement that operation, with retained C references.
Ray directions/magnitudes are cached by angle; position/map data remain live.
Color/texture share one
cache byte, and height zero invalidates a column. Only visible actors are sorted
and visited during composition.
There is no intermediate background-only erase of an opaque foreground pixel.
Unchanged weapon/crosshair columns stay cached; flash on/off invalidates its six
columns. The minimap changes only old/new player cells. Pause, mute and unchanged
HUD fields do not repaint the scene. Camera motion can dirty the entire view.

Every six observed VSYNC flags, controls are sampled into an eight-entry command
queue. Rendering checkpoints poll VSYNC and bounded input, but never simulate
inside a partially drawn frame. The main loop drains up to eight commands in
order; overflow drops the newest command and increments a diagnostic counter.
Pause/help/input loss discard queued movement and transient requests. A movement
unit is 1/8 tile; speed 1..3 applies collision-checked substeps. Diagonal walking
and strafing are normalized; turning is 1/128, 2/128 or 3/128 revolution per step.
VSYNC is checked between actor projections as well as columns. Visual refresh
remains slow, even though sustained simulation follows the video clock in the
tested streams. No interrupt wiring or 60 FPS claim is implied.

PSG channel 0 carries the weapon; channel 1 carries feedback. Attacked feedback
is an impact-noise transient followed by falling triangle tones (330 then 180), so a simultaneous shot does
not suppress it. Effects advance on observed VSYNC, including during rendering
and terminal displays. Pause/help/reset/exit stop owned audio; mute is immediate.
A struck sentinel briefly flashes its body and staggers before resuming movement.
The attack banner shows `[^]`, `[>]`, `[v]` or `[<]` for the latest attack's
direction relative to the view at impact. The indicator clears as damage feedback
expires; no full-screen flash or foreground erase is used.

## Validation

`make test_raycast` runs both-compiler model/buffer fixtures and a 6502 MMIO
code-generation check. `make test_raycast_guest` builds/stages first, then boots
the existing emulator through ROM, FAT and the shell on both CPUs. For already
staged builds use `scripts/test/test_raycast.ps1 -Guest -Faults` directly. No emulator device
changes or host-rendered substitutes are used.

Model checks cover every map cell against the preceding layout, 128 orientations
x 80 rays, every supported wall height/texture and boundary colors, other rooms and
subcell fractions, native/C work-record and reciprocal equivalence, cardinal/diagonal
contacts, collision, turn wrap, rounding, cooldown, wall occlusion, attack/death
and gated victory. Guest checks drive the title menu with pad 1, open Help,
return with Y, start with A and verify Quit wraps from the first entry. The
campaign checks use X for retry, zone advancement and final wrap, including a
held X through victory followed by release and a fresh press. They also cover
actual HUD digits, strafing,
key/locked/open-door transitions, medkits, hit-flash fade, all four attack
directions, attacked sound plus simultaneous fire, independent turn settings,
movement/turns, combat,
pause/mute dirty regions, input-loss pause, restart, terminal screens, PSG stop,
palette restoration, missing/corrupt module recovery, Q/Ctrl-C and two consecutive cached launches. Read-only
stack sampling checks reserves. A bounded stream sends 10 repeated SNES reports
per second for two simulated seconds, then checks release and an empty queue;
this does not establish maximum-rate or mouse behavior.

Screenshots: `output/tests/raycast/frame-<cpu>-*.bmp`. Build/test logs are under
`output/logs/raycast-*`. Original and follow-up measurements follow below.

Saved guest captures: [65C02](images/raycast-6502.png) and
[Z80](images/raycast-z80.png). These are snapshots from the emulator's VERA
renderer running the shipping COM, not illustrations or host game renders.

## Prototype evidence, 2026-12-07

Both-compiler models, buffer bounds, unindexed MMIO, both-CPU native guest
combat/lifecycle/stream checks and memory gates pass. Original binary/map hashes,
sizes and measured movement samples are in [the evidence CSV](RAYCAST_EVIDENCE.csv).
The binaries were built from the uncommitted working tree based on the recorded
Git commit. The CSV identifies those artifacts; it does not claim a clean commit.

| Representative update at simulated 10 MHz | 65C02 | Z80 |
| --- | ---: | ---: |
| 80-ray textured movement | about 0.58 s | about 0.86 s |
| 40-ray textured movement | about 0.50 s | about 0.76 s |
| Sampled stack reserve beyond its lower gate | 476 bytes | 573 bytes |

The sample is one forward movement after a fresh arena reset, plus a cached
relaunch sample. The 40-ray sample follows the controls/lifecycle sequence.
These are bounded emulator measurements, not hardware timing, universal frame
times or isolated equivalent-output optimization benchmarks. Idle views reuse
geometry; camera movement remains slow on these 8-bit CPUs.

The developmental flat-wall build sampled 0.37/0.53 seconds for movement; the
first textured version sampled 0.87/1.23 seconds. Those builds had different
features and fixes and are not an equivalence benchmark. Local frozen early
COM/maps are retained under `output/tests/raycast/baseline` for investigation.

The 6502 build keeps the required 512-byte app stack gate, with sampled C-stack
use of 36 bytes. Z80 code remains below its fixed $7800 BSS, BSS remains below
the boot vectors, and sampled SP stays above $8000. Repeated 10-Hz controller
streams reached queue maxima 1/2 on 6502/Z80 and drained completely after release.

For a short physical check on each matching board: launch `GAMES/RAYCAST`, walk
into a wall and turn, R to reset, hold Space to clear the central sentinel,
toggle pause/mute, then Q back to the shell and relaunch/exit with Ctrl-C.
Confirm image, sound, held controls and console recovery. The user reports the
initial prototype functioning well enough on both boards (2026-12-08); visual
confirmation of the updated compositor remains open.

The Z80 compiler required separate event booleans combined at return, plus
volatile HUD snapshots: generated code lost conditional local OR stores (even
with a volatile accumulator) and reused a comparison subtraction as a display
argument. Both event values and
actual guest digits are tested. Reset checks wait for an observable reset before
accepting a new frame, avoiding a frame already in progress.

## Foreground redraw follow-up, 2026-12-08

The first renderer invalidated every weapon/crosshair/actor column after each
paint. On the next update it streamed background-only columns before drawing
foregrounds again at the end of the view. That exposed background through the
gun and crosshair, and temporarily removed the sentinel. The long frame time
made this visible even without moving the camera.

Foregrounds now compose into the existing RAM column before either stripe is
streamed. Projected actor geometry is cached by identity; changed actors dirty
their old/new column bounds, including removal and occlusion changes. The gun
and crosshair no longer force a repaint every update. Flash on/off remains an
intentional visual change. World updates still progress by columns; this does
not add frame buffering or claim to remove all low-frame-rate motion judder.

The same read-only DATA0-write probes were run against frozen old binaries and
the replacement on both CPUs. [Hashes, sizes and counters](RAYCAST_REDRAW.csv)
identify both uncommitted builds. Frozen old COM/maps and images remain under
`output/tests/raycast/redraw-baseline`; logs are `output/logs/raycast-redraw-*`.

| Both CPUs, same bounded probe | Before | Composed columns |
| --- | ---: | ---: |
| Viewport bytes written on first unchanged idle update | 4,026 | 0 |
| Wrong-color writes to sampled gun / crosshair / sentinel bytes during idle | 2 / 2 / 1 | 0 / 0 / 0 |
| Viewport bytes written during one forward step | 21,914 | 20,448 |
| Wrong-color writes to sampled gun / crosshair bytes during movement | 2 / 2 | 0 / 0 |

Firing also preserves the sampled solid gun/crosshair bytes; the muzzle flash
is allowed to change. The old sentinel body sample disappears after a kill.
Completed initial BMPs are byte-for-byte identical to the old renderer on each
CPU. Both-compiler model/MMIO checks, full native lifecycle/combat/controls,
cached relaunch, setup cancellation, palette/audio cleanup, stream and stack
checks pass. These checks observe transient writes, not only final screenshots.

The controlled movement samples are 577.1 ms on 6502 and 839.9 ms on Z80, versus
575.7/853.0 ms with the same probes on the old binaries. This addresses visible
erase/repaint rather than promising a higher frame rate. COMs grow by 366/442
bytes on 6502/Z80. The 6502 code+BSS end moves from $77EC to $79BB (still below
the $7D00 stack gate); Z80 fixed-BSS end moves from $7B9D to $7C1B (below the
boot vectors). Sampled stack reserves remain 476/573 bytes.

Both staged COMs and managed emulator images contain the replacement. Copy only
the matching `output/sd/<cpu>/GAMES/RAYCAST.COM` to each board. Launch with the
qualified `GAMES/RAYCAST` to force a reload if a bare command was cached. Restart
an existing emulator session to load its refreshed SD image.

The initial functional hardware report is recorded; this updated visual behavior
has not yet been confirmed on hardware. The narrow follow-up is to watch the gun,
crosshair and sentinel while standing still, walking/turning and firing. Broad
gameplay/hardware acceptance is not reopened by this graphics-only change.

## Remaining boundary

This is one small playable arena, not original Doom compatibility. Floors and
ceilings are flat, detail is procedural and aim is horizontal. The later batches
add the keycard/security door and medkits described above; no WAD loader,
varying floor heights, save games, music, mouse look or campaign is claimed.
The earlier redraw measurements/handoff above are historical. Install the
current matching COM and both OVLs using [the revision-8 handoff](RAYCAST_INVENTORY_PASS.md).
Both boards function by user report. The subsequent
[physical 40/40R benchmark](RAYCAST_BOARD_BENCH.md) separates render time from
paced picture frequency; it also documents the optional RAYBENCH diagnostic.
The [subsequent Z80 pass](RAYCAST_Z80_SPANS.md) improves measured board rendering
and paced picture frequency with native wall changes, actor coverage and an
arithmetic ABI adapter. Its staged Z80 folder is installed; 6502 files are unchanged.
The [latest address/pacing pass](RAYCAST_Z80_ADDRESS.md) adds batched register
transport, hoists per-frame address constants and resumes queued commands sooner.
It is measured/installed on Z80, with unchanged pixels and no dropped commands.
The [following exact-height/ray-math pass](RAYCAST_Z80_HEIGHT.md) is also installed
and measured on Z80. It preserves pixels and model timing; its report separates
render gains, picture count and mixed presentation-latency results.
The [projection/page-fill batch](RAYCAST_Z80_BATCH.md) is installed and validated
on COM4, with about 1.0%/1.2% lower physical fixed render time in 40/40R,
unchanged paced picture counts and zero drops. The engine column layout changes
within its existing private memory region; emulator fixed windows agree within
about 0.24% for this workload.
The following [traversal/seam/reciprocal batch](RAYCAST_Z80_CORE.md) is installed
and validated on COM4: fixed render times improve about 4.5%/4.8%, with
20/22 paced pictures instead of 19/21 and unchanged pixels. Its single Z80 board
comparison now passes: 164.86/147.58 ms fixed render time, zero drops and root return. The 6502 and both modules remain unchanged.
The next [actor/bounded-row batch](RAYCAST_Z80_ROWS.md) is installed and passes
the board comparison: about 0.6% lower emulated fixed render time, 2..4% lower open-scene maxima
and essentially unchanged near-wall costs. Short wall-band transfers retain
exact full-column pixels, validated at every raw transport return. Its combined
Z80 hardware comparison now passes: 163.50/146.84 ms fixed rendering, no drops
and root return. No 6502 or module update is required.
The [code/frame-ray batch](RAYCAST_Z80_TIGHT.md) is installed and physically
validated: 162.49/145.24 ms fixed rendering, no drops and root return, with 73
bytes recovered. The [dispatch/transfer batch](RAYCAST_Z80_DISPATCH.md) is installed
and physically validated: 158.76/142.34 ms fixed rendering, about 2.3%/2.0%
faster than its predecessor, 21/23 paced pictures, zero drops and root return.
The [foreground/cast setup batch](RAYCAST_Z80_SETUP.md) is installed
and physically validated on COM4 at 157.25/140.88 ms fixed work, 21/23 paced
pictures, zero drops and root return.
The [combined CPU pass](RAYCAST_PORTABLE_BATCH.md), 2026-12-10, is
installed and passes the automatic comparison on COM3/COM4. Physical fixed
40/40R means are 85.57/76.08 ms on 6502 and 148.01/131.58 ms on Z80, within
0.6% of the unchanged emulator profiles. Both boards have zero drops, matching
pose/health and root return. Paced pictures are 32/32 on 6502 and 23/25 on Z80;
the emulator's Z80 40 count is 22, so paced behavior remains a separate result.
Emulator fixed-work gains are 4.2%/6.0% on 6502 and 5.6%/6.4% on Z80; all nine
scene maxima improve on each CPU. Pixels and overlays remain identical. Portable
and native changes were trialled across CPUs, with slower/oversized experiments
rejected and coupled assembly grouped behind independent backend guards.
The 6502 leaves one byte before its 512-byte stack reserve; Z80 benchmark image
headroom is 77 bytes. Further additions require space recovery. No further SD
update or hardware repeat is pending for this selection.
The following [space/render/input pass](RAYCAST_REFINEMENT.md) is installed
and physically validated on both boards. It reuses phase scratch on 6502, expands wall-buffer reuse on Z80,
and delivers fire/use taps to an already queued step sooner. Emulator checks
pass; both boards complete all physical trials without dropped commands and
return to the root prompt. Fixed timings agree with the emulator within 0.5%.
See its report for measured gains,
small scene tradeoffs, size limits and reproduction commands. New levels,
enemies, music and saves remain deferred until optimization work is closed.

The following [remaining performance/memory pass](RAYCAST_FINISH.md) is
physically validated on both CPUs. Its report
closes the current inventory with measured selections, rejections and limits,
including input-link overload. Physical acceptance passes; proceed to the
user-authorized polish and levels phase. No new content is in this build.
The [remaining optimization inventory](RAYCAST_OPTIMIZATION.md) enumerates known
candidates and constraints; ordered next work lives in [NEXT_WORK](../NEXT_WORK.md).
