# Complete Game Delivery Plan

2026-12-28: [BRICKRUN accepted on 6502 and Z80](BRICKRUN_RELEASE.md).
The original delivery checklist below preserves the earlier planning scope.

2026-12-03: BRICKRUN hardware feedback batch accepted: user validates the mouse fix on 6502 and full game with mouse fixes on Z80. No further hardware checks are pending for this batch. Shared SDK settings and bounded collision/pacing evidence are now implemented; settings persistence/reset is also accepted on both boards. Strict worst-case timing and difficulty/release polish remain future work.

Status (2026-12-03): the first playable native candidate is [BRICK RUN](BRICKRUN.md),
with five embedded levels, menus, all three inputs and shared audio/graphics.
Both production compiler model/rectangle fixtures and emulator lifecycle/control
checks pass, and the current hardware gameplay/mouse batch is accepted on both
boards. Worst-case pacing and deeper collision stress remain future release
work; this document still defines the full boundary. Existing GAME.COM
remains a hardware diagnostic. The shared PSG/amplifier milestone is accepted on
both boards; no older sound bring-up test is pending.

## First Game Choice

Recommend an original Breakout-style brick breaker first. It naturally supports
mouse movement, keyboard movement, and an SNES controller, and builds on the
existing sprite/bitmap pipeline. A falling-block game is a good second project:
it is simpler to render and strong for keyboard/controller play, but mouse
controls are less natural. Both should use original names, art, sounds, and
levels rather than depending on commercial game assets.

| Consideration | Brick breaker | Falling blocks |
| --- | --- | --- |
| Main challenge | Stable collision/physics and smooth paddle response | Rotation, locking, line clear, repeat timing |
| Rendering | Static brick field, moving ball/paddle, small dirty updates | Small grid and text; low bandwidth |
| Mouse | Direct relative paddle movement | Optional menu input or explicit placement rules |
| Best initial use | Showcase all three input paths | Follow-up deterministic logic/portability workload |

## Finished Release Scope

`GAMES/BRICKRUN.COM` should launch without a user-supplied bitmap and include:

- Original title screen, control/help screen, readable score/lives/level HUD,
  complete playfield, paddle, ball, bricks, and visual collision feedback.
- At least five intentionally designed levels, a defined difficulty curve,
  launch/serve, lives, scoring, victory, game over, restart, pause, and quit.
- Original bounce, brick, life-loss, and victory sounds, with mute. Sound must
  stop on every exit path. Start with PSG effects; music and PCM are optional.
- Keyboard, mouse, and SNES controls, including menu and pause/quit behavior.
- Clean error screens for missing/corrupt assets and a reliable return to the
  shell. Persistent high scores are optional; a session best is sufficient for
  the initial complete game.

Exclude power-ups, multiplayer, level editors, and elaborate music until the
complete baseline works within both current CPU budgets.

## Files And Rendering Plan

```text
src/apps/games/brickrun/brickrun.c  Lifecycle, input/menu policy, original sound data
src/apps/games/brickrun/model.*    Pure fixed-step physics and deterministic state
src/apps/games/brickrun/render.*   Shared bitmap/sprite/text service consumers
src/apps/games/brickrun/assets.h   Generated palette and packed sprites
src/apps/games/brickrun/levels.h   Generated five-level health maps
assets/games/brickrun/game.json    Editable original palette/art/levels/attribution
scripts/build/generate_brickrun_assets.ps1  Validated deterministic conversion
scripts/test/test_brickrun.ps1         Both-compiler fixtures and optional guest tests
tests/games/brickrun/             Physics, rectangle guards and UI/input guest cases
```

Reuse the current 320x240 4bpp display path initially. Prefer a static playfield
uploaded once, ball/paddle sprites updated each frame, and dirty brick/HUD
updates; never re-upload a 38,400-byte background every frame. Measure bitmap
patch cost against a small tile renderer before adding tile complexity.
Extend `app_vera_gfx.*` only where another app can use the behavior. The current size-aware sprite helper supports the 16x16 ball and three paddle segments; use the four leased slots while preserving OS cursor slot 1.

- [x] Original editable art, five layouts, palette and attribution are in game.json;
  the generator emits checked headers. Resource ranges/packing are documented
  in assets/games/brickrun/README.md and candidate hashes in BRICKRUN_MANIFEST.csv.
- [x] Initial resources are embedded in the 8.3-named BRICKRUN.COM. The current
  616 bytes of raw art/palette/level data do not justify external files or bank
  allocation. Revisit shared app_resource only if larger resources require it.
- [x] Renderer uses existing session capture/restore, four leased sprite slots,
  protected font/cursor regions and a clear before bitmap display. Console
  messages occur before capture/after cleanup. Host/guest bounds and restoration
  checks pass; physical gameplay remains the separate gate below.

## Input And Timing

The common headers and their app-linked implementations must also be usable by
BASIC's device bindings: extend `app_input.h`, `app_vera_gfx.h`, and resource
helpers, then add focused action/session/timing/audio interfaces. An optional
`app_media.h` can group includes without becoming a monolithic driver. Expose
general drawing/input primitives separately from Breakout-specific actions so
an original Gorilla-style BASIC game can use them too. The initial Ctrl-C and VERA audio milestones are accepted on both boards.

Use `app_input_poll` and app-linked action mapping. Maintain key down/up state
for held movement, SNES state plus button edges, signed mouse movement with
clamping, and mouse button edges. Existing `app_input_snes_state()` is a base,
not a complete action system. Bound event draining each frame so sustained input
cannot starve simulation; define stale-state recovery after overflow/disconnect.

| Action | Keyboard | Mouse | SNES port 1 |
| --- | --- | --- | --- |
| Move paddle | Left/right or A/D held | Relative horizontal movement, clamped | D-pad left/right |
| Launch/confirm | Space/Enter | Left click | A/B |
| Pause/resume | P | Menu/pause target | Start |
| Quit | Q/Escape with confirmation | Pause-menu Quit target | Select then confirmation |
| Menu selection | Arrows and Enter | Pointer and click | D-pad and A/B |

Provide a serial character fallback with bounded movement impulses or a short
hold timeout, since serial input has no key-release events. Confirm how serial
characters reach graphics apps before claiming that fallback. If devices are
used together, the last active movement device owns the paddle until another
movement event; pause/quit remain available on every supported device.

Use a fixed simulation step with fixed-width integer/fixed-point arithmetic.
The current contract targets one step per observed VSYNC and drops missed wall
time with no catch-up burst. Heavy work can slow simulation. The bounded pacing
report measures that limitation; preserving wall-clock speed at a strict target
remains a release decision. Pause time on menus and avoid CPU-speed-dependent busy delays.
Prefer verified VERA frame/status polling with a timeout initially; resident
interrupts are a separate planned feature and must not be enabled speculatively.

For collision, test walls, paddle edges, brick corners, and multiple hits in one
step. Use bounded substeps or swept collision to prevent tunneling at maximum
ball speed. Define deterministic contact ordering and paddle bounce angles so
the ball cannot get stuck in repeated overlap or nearly horizontal motion.

## Delivery Tasks And Acceptance

1. [x] Prototype the pure C model with placeholder geometry; compile a guest
   sprite/paddle slice on both targets and record code/BSS/stack/frame budget.
2. [x] Implement complete collision, scoring, five levels, serve/lives, win/loss,
   and deterministic replay with a fixed seed.
3. [x] Finish all three control paths, menus, pause/restart/quit, and serial
   fallback; test held controls, button edges, mouse sign/clamping, and overflow.
4. [x] Build original embedded art/levels and effect data;
   generation/staging is integrated in the existing make targets for both CPUs.
5. [x] Add Ctrl-C checkpoints and one cleanup path for normal exit, setup/video
   failure and input loss. Restore owned display/audio without clobbering OS
   state. Embedded assets require no runtime asset files or allocated banks.
6. [ ] Test model edge cases and deterministic state hashes on a host build.
   Smoke-test real SD launch, complete wins/losses, restart, and quit on both
   physical boards. Compare frame pacing on each; run emulator replay when
   available without making it the only acceptance evidence.
7. [ ] Ship controls, screenshots, asset attribution, measured size/frame results,
   and a complete staged SD tree requiring no separately downloaded art.

Acceptance includes repeated launch/quit with no bank leaks, shell typing and
cursor restored, no stuck PSG channels, responsive mouse/keyboard/SNES play,
correct maximum-speed collision, and acceptable pacing on the slower board.

## Follow-Up Falling-Block Game And Open Questions

For a second original game, use `src/apps/games/blocks/` and the same input,
graphics-session, assets, and timing helpers. Specify grid dimensions, piece
set, rotation/kicks, spawn/lock behavior, gravity, soft/hard drop, repeat delay,
line clears, score, progression, loss, and pause before implementation. Test
rotations at walls and stacks, multi-line clears, and deterministic piece
generation. Ship its own original tiles, menus, sounds, and complete lifecycle.

Current choices: BRICK RUN brick breaker, both CPUs at 10 MHz, relative mouse
movement with implemented 1..4 sensitivity, shared PSG sound and session-only
best score. Both boards already have accepted input and stereo audio paths.
The current physical gameplay/mouse batch is accepted on both boards. The final
strict minimum-frame-rate/equal-wall-clock goal remains future work; sampled
phase costs and the retained no-catch-up policy are documented in
[the pacing report](../completed/games/BRICKRUN_PACING.md). Persistent
SDK settings are implemented; scores and the second game are later work.

Current follow-up: shared settings are implemented (physical persistence/reset accepted on both boards). Both production compilers pass bounded maximum-speed/corner tests and a normal-simulation five-layout bot. See BRICKRUN.md for phase costs and the remaining worst-case timing boundary.
