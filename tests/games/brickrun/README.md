# BRICK RUN checks

For a rendering/compiler-only follow-up, use `scripts/performance/profile_brickrun.ps1`
instead of reopening unrelated suites. Its `brickrun-budget` guest runs 52
controlled phase probes per CPU, exclusive work budgets, model/bitmap hashes,
read-only stack sampling, and a forced-stall recovery check. Optional
`-BaselineCsv` compares equivalent output; `-RecordBaseline` captures historical
costs without accepting candidate timing gates. The emulator core is unchanged.
See [pacing evidence and limits](../../../docs/completed/games/BRICKRUN_PACING.md).

Build: `make app_6502_BRICKRUN app_z80_BRICKRUN`.
Run model/pixel fixtures: `make test_brickrun` (also part of `make test`).
Run full guest controls/lifecycle: `scripts/test/test_brickrun.ps1 -Guest` after
building the existing emulator core. `-Machine 6502` or `-Machine z80` limits
guest runs; pure-model and rectangle checks still cover both compilers.

The portable fixture helper builds cc65/sim65 and production Z80 binaries with
the same source. Failure markers include the assertion line; incomplete fixtures
time out. Model replay hash 20327 is an explicit regression for the documented
5,000-call input trace. Keep independent expected geometry/lifecycle assertions
alongside it; a matching hash alone does not prove good collision behavior.

`guest.inc` reuses the existing tests/basic/guest.c ROM/shell/input/video harness,
which already covers native demos as well as BASIC. It inspects the named model
instance using the matching build's map, never a hard-coded variable address.
This is debugging/test visibility, not a guest ABI or serialized save format.
Tests wait for completed board sprites/state transitions rather than assuming
that an early text label means slow initial drawing has finished. Failures save
a screenshot; native stderr is preserved before the harness checks its exit code.

Results, screenshots, maps and logs go under ignored output/. Physical test scope
and open timing/collision/release gates are in [BRICKRUN](../../../docs/games/BRICKRUN.md).
No BASIC or old amplifier hardware suite is required for this new game candidate.

Responsiveness regressions add fractional mouse/count extremes, bounded burst
catch-up, target handoff and delayed held-menu repeat under both compilers.
Native probes preserve sentinel pixels across menu hover/selection/mute, verify
the arrow resource and cap observed per-step paddle motion. Controlled contacts
are injected at a frame-wait boundary and timed through real physics/rendering,
with/without sound. Static HUD pixels must survive and score digits must update.
Contact probes now enforce a 22-ms bound on both CPUs. Sustained input probes
run a moving ball for one second at 80/100 external reports per second, using
the installed firmware's relative-motion accumulation in the fixture. They
require 55..61 steps, all report counts preserved in final paddle displacement,
and no queued packet after settling. The emulator itself is unchanged. Raw
uncoalesced traffic above transport capacity is a separate overload workload.
Sensitivity probes verify visible minimum/maximum, saturation and preservation
of field pixels. Portable media fixtures check pending-VSYNC acknowledgement,
unrelated flags, timeout/abort and position-only sprite attribute preservation.
The title-to-play probe activates the mouse arrow, clicks Play and verifies
sprite zero uses the ball image after the transition. This catches old-scene
pointer writes that position-only gameplay updates would otherwise preserve.

An optional smoke-test NativeRoot selects matching COM/maps for local baseline
comparison and fails if an explicitly requested artifact is missing. Historical
baseline runs set JRE8BOS_BRICKRUN_BASELINE=1 to record the old failing behavior
without enforcing new redraw/timing assertions. Default candidate tests always
enforce the new assertions. Never interpret that baseline-capture mode as
acceptance of a candidate. All emulator/device models remain unchanged.

The stress fixture clears all five layouts through normal simulation with a bounded paddle bot: 32,354 steps, three lives, score 2460, hash 32403, on both production toolchains. Geometry tests cover every brick at maximum vertical speed, side normals, narrow gaps, wall/top and paddle edges. Saved settings have a separate test_game_settings.ps1 -Guest suite and an accepted scoped hardware scenario.
