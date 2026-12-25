# RAYCAST checks

- `make test_raycast`: actual cc65/sim65 and z88dk/ticks fixtures for the map,
  rays/collision, combat states/flags and bounded DATA0 buffer transport. Also
  checks the generated 6502 buffer stores remain unindexed.
- `make test_raycast_guest`: build/stage both matching COM/OVL sets and run native acceptance
  through the existing emulator library. Base SD system staging must exist.
- `scripts/test/test_raycast.ps1 -Guest -Machine 6502` (or `z80`): use already staged
  binaries for one board. Portable fixtures still cover both compilers.
- `scripts/test/test_raycast.ps1 -GuestOnly -Faults`: run only staged guest lifecycles,
  memory gates and missing/corrupt-module recovery after separate model/probe runs.
- `scripts/test/test_raycast_native.ps1 -Kernel columns` / `-Kernel half-columns`:
  compare all VRAM, page crossing, exact DATA0/DATA1 write counts and restoration;
  add `-Reference` for the C transport.

The native harness boots unmodified ROM/SYSTEM, CD's to shipping GAMES and uses
bare RAYCAST twice to cover cached startup. It exports the actual VERA output,
checks HUD glyphs against the model, exercises serial/retained SNES controls,
combat, speed/detail, loss/pause/reset, audio stop, palette restoration and
setup cancellation. A read-only trace samples stack minima. Controlled win/loss
setups mutate only game model state after an observable reset, never emulator
timing/devices. Private packed guest offsets must change with `rc_game` layout;
typed model tests independently compile that layout with both guest compilers.

The redraw probes observe guest DATA0 and DATA1 writes. The first unchanged update
must write no viewport bytes; during walking and firing, sampled solid gun and
crosshair bytes must never become background temporarily. Idle also checks a
sentinel body sample; after a kill its old body sample must be removed. The
`REDRAW` lines report byte writes and wrong-color writes, not final screenshots
alone. `JRE8BOS_RAYCAST_REDRAW_BASELINE=1` explicitly permits the old failing
renderer for before/after investigation; leave it unset for regression checks.

Revision 7 covers held input/release in 80, 40 and 40R, compares every sampled
40R row against normal 40-ray output, checks dark unsampled rows and help/return,
and verifies paused mode changes and full-row restoration. Order/ray fixtures
validate the center-first permutation and exact native setup against frozen
references. Center timers exclude input-sample wait and display scanout.

Current evidence is [RAYCAST_RESPONSIVE](../../../docs/games/RAYCAST_RESPONSIVE.md);
remaining candidates/limits are in the [optimization inventory](../../../docs/games/RAYCAST_OPTIMIZATION.md).
Historical profiling scripts need their named local baseline snapshots under
ignored output; current build/model/guest checks do not require those snapshots.

Artifacts/logs live under `output/tests/raycast` and `output/logs/raycast-*`.
The [game guide](../../../docs/games/RAYCAST.md) owns evidence and limitations.
