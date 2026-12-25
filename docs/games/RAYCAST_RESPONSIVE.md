# RAYCAST turning, center-first drawing and responsive scanlines

2026-12-08. Following the [paired-column batch](RAYCAST_PAIRED.md), the user
reports that the game is looking good and selected all three proposed next
changes: faster turning, center-first rendering and optional reduced vertical
detail. All three are implemented together. These are emulated measurements;
the new package's physical comparison remains pending.

## Behavior and controls

`V` now cycles **80 -> 40 -> 40R -> 80**. The default remains 80 rays at full
vertical detail. Normal 40-ray mode also keeps full vertical detail.

**40R** uses 40 rays and samples 72 of the viewport's 144 physical rows. The
alternate rows are dark scanlines; geometry keeps its original aspect and
the HUD, minimap, title/help and settings stay at full resolution. This is an
explicit picture-quality tradeoff. Press V again to restore normal 80-ray
output. R by itself still restarts the arena. Settings remain session-local.

Entry into 40R clears the viewport once so unsampled rows cannot retain old
walls or actors. Clearing waits for an actual render if the game is paused;
header updates do not repaint the paused world. Leaving 40R invalidates the
view and restores every row. The initial one-time clear is excluded from steady
movement measurements below.

Drawing proceeds in intact even/odd column pairs: `38,39,40,41,36,37,42,43,...`.
The aiming area updates first, then the edges. Every column still gets its turn;
this does not restart frames or starve edges during held input. Existing dirty
region checks remain: unchanged pixels need not be rewritten. The finished
normal-mode viewport is unchanged.

## Implementation and budgets

- 65C02 camera-plane setup uses a compact private C-callable ray routine with
  exact byte products, sign application and its existing 320-byte reciprocal
  cache. A small shared-C accessor resolves the checked module's sine function.
- Z80 retains its 640-byte direction/reciprocal cache. A private leaf computes
  only cold camera-plane terms, writing the cache entry's dx/dy fields and
  preserving IX/IY. C owns angle invalidation and the live cast call. The two-arg
  setup helper uses the ordinary installed compiler ABI, not its single-argument
  fastcall convention.
- Both texture multiply loops stop when remaining multiplier bits are zero,
  retaining exact modulo-16-bit results for full-width arguments. No approximate
  reciprocal, narrower direction contract or changed rounding was introduced.
- A compact native 65C02 order helper and the C counterpart implement the same
  complete center-first permutation. Pair reuse in 40-ray mode is preserved.
- The paired writer samples even source rows and selects stride320 in 40R.
  It writes 11,520 viewport bytes per full update instead of 23,040. RAM wall/
  foreground composition still uses all 144 source rows, preserving exactly the
  sampled pixels, depth tests and opaque gun/crosshair composition. CPU work is
  therefore not halved merely by halving the transfer count.
- DATA1 capture is unrolled in shared C and restoration uses the existing raw
  address transport. Bounded HUD decimal subtraction replaces promoted division
  for health/kills, which are at most 100. These changes recover frontend space.

The private package revision is **7**, including the menu's new three-mode
legend. Install COM and both OVL files together. OS/SDK ABI, ROM, SYSTEM,
adapter firmware, emulator/devices, simulation frequency and global compiler
profiles are unchanged. All code/art remains original; nothing was borrowed.

65C02 COM is 19,169 bytes, with code/data/BSS ending at `$7CF8`: 520 bytes to
the stack top, retaining the required 512-byte gate. Observed software-stack
use is 189 bytes. Z80 COM is 17,077 bytes, fixed BSS ends at `$7D74` below
`$7E00`, and observed stack minimum is `$8185` above `$8000`. Engines still end
at `$25FB` / `$2153`. No memory window or reserve was expanded for these features.

## Measurements

Fresh baseline builds, maps and images are under
`output/tests/raycast-responsive/baseline`; the selected build and C-setup
comparison are saved beside them. Both emulated CPUs run at 10 MHz. Full-update
timers begin after the requested pose change is observed and end at completed
rendering, sampled every 1,000 cycles. They exclude command delivery/sample wait
and are neither total input latency nor average FPS.
[Raw cycles and call scopes](RAYCAST_RESPONSIVE_FRAMES.csv).

| CPU / sample | Preceding 80-ray build | New 80-ray build | New 40R |
| --- | ---: | ---: | ---: |
| 65C02, straight movement | 107.4 ms | 99.2 ms | 79.0 ms |
| Z80, straight movement | 217.0 ms | 212.1 ms | 167.8 ms |
| 65C02, fresh angle | 120.2 ms | 114.7 ms | 86.8 ms |
| Z80, fresh angle | 250.3 ms | 244.6 ms | 187.4 ms |
| 65C02, walking at new angle | 109.1 ms | 103.7 ms | 81.6 ms |
| Z80, walking at new angle | 222.1 ms | 217.0 ms | 173.5 ms |

The last write to both central aiming columns (39/40) is observed separately:

| CPU / sample | Prior center completion | New center completion |
| --- | ---: | ---: |
| 65C02, straight movement | 59.7 ms | 13.7 ms |
| Z80, straight movement | 118.5 ms | 23.1 ms |
| 65C02, fresh angle | 67.9 ms | 15.8 ms |
| Z80, fresh angle | 136.6 ms | 26.9 ms |

These center timers also begin after the pose is observed; they do not include
input sampling or display scanout. Center-first drawing changes presentation
order rather than claiming that the entire frame is finished at that point.
The transient observer counts both DATA0 and DATA1, not only screenshots.

Replacing just the new ray-setup paths with C gives 106.1 / 214.7 ms for walking
and 118.9 / 247.9 ms for a fresh angle (65C02/Z80), with the other new changes
retained. Both native choices improve their combined-game comparisons. The
isolated 65C02 C-setup benchmark ends at `$7D6A`, beyond the release stack gate,
and is never shipped. C call scopes are exclusive and span a wider input/wait
window; their sums are not the movement timer denominator.

## Validation and reproduction

Build/stage with `make raycast`. For existing base systems, the app-only build
is `make -o system_6502 -o system_z80 app_6502_RAYCAST app_z80_RAYCAST`, followed
by `scripts/build/stage_raycast.ps1`. Both managed emulator SD images are refreshed.
`make test_raycast_guest` runs the complete models, native probes, guest/control/
combat/audio and module-failure checks. After separate model/probe runs,
`scripts/test/test_raycast.ps1 -GuestOnly -Faults` runs the production guest and gates.

`scripts/performance/profile_raycast_responsive.ps1` measures the frozen baseline, selected
80-ray mode, 40R and per-CPU C setup substitutions, then restores/stages the
selected build even after a failed measurement. The script requires the saved
baseline above; it does not infer a baseline from stale current output files.
`RAYCAST_6502_RAY=c` / `RAYCAST_Z80_RAY=c` select the C setup references.

Both native/C full and half column probes compare all 128 KiB of VRAM, force
source-page crossing and validate untouched rows/tails, exact write counts,
CTRL=0 and DATA1 restoration. The order fixture checks all 80 columns once,
intact pairs and increasing distance from center. Both production arithmetic
paths pass the frozen all-angle ray/game model, including warm-cache poses,
door changes, direct casts and signed/fractional boundaries. Existing projection,
foreground, wall, span, map/collision and rectangle checks also pass.

Both complete guest suites pass. Each mode is exercised with a two-second held
turn and release: 19-20 steps, no dropped commands, drained queues, stable release
and observed video counts matching device counts. The guest compares every
sampled 40R row with normal 40-ray output at the same reset pose and requires
every unsampled row to be `$11`; it repeats that comparison across help/return.
It checks mode changes while paused, removal of the R marker and restoration of
full gun rows when leaving 40R. Initial normal viewport bytes match the preceding
build on both CPUs ([hashes](RAYCAST_RESPONSIVE_VIEWPORT.csv)).

The full guest's separate 40R movement samples are 78.8 / 167.5 ms; normal
40-ray samples are 84.9 / 185.2 ms. Title/help/settings, key/door/medkits, hit
expiry, directional feedback, simultaneous shot/attacked audio, terminal states,
cached relaunch, setup cancellation, module faults and console/palette/PSG cleanup
pass. No transient sampled gun/crosshair erase is observed during movement.

Logs: `output/logs/raycast-responsive-models.log`,
`raycast-responsive-final-guest.log`, `raycast-responsive-{columns,columns-c,
half-columns,half-columns-c}.log`, and per-case logs named in the raw CSV.
[Source identities](RAYCAST_RESPONSIVE_SOURCES.csv) and
[artifact identities](RAYCAST_RESPONSIVE_ARTIFACTS.csv) identify the selection.

## Hardware handoff

Packages are `output/releases/RAYCAST-RESPONSIVE-<cpu>-20261208.zip`, each with
matching GAMES/RAYCAST.COM, RAYENG.OVL and RAYMENU.OVL, instructions and checksums.
Copy all three files together and run `GAMES/RAYCAST` to force reload. No ROM,
SYSTEM or adapter update is needed. Restart an existing emulator for its refreshed
image. Compare turning and center response in normal 80 mode, then press V twice
for 40R and judge its speed/scanline tradeoff. V once more returns to 80.
