# Complete Game Delivery Plan

Status: proposed. See [delivery overview](SOFTWARE_DELIVERY_PLAN.md) for shared
dependencies. Existing `src/apps/game.c` is a sprite/asset demonstration, not a
finished game; keep it as a diagnostic reference.

Reviewed 2026-11-29: shared input/actions, frame polling, bitmap/sprite/resource
helpers, session cleanup and raw PSG APIs already exist. Build the game on
those services; graphics text, scrolling and four sprite resources are accepted on both CPUs; timed PSG core and BASIC/native consumers are hardware-accepted on both CPUs (2026-12-03) in
[NEXT_WORK.md](NEXT_WORK.md). The alternate amplifier/physical PSG test is still
open. None of this marks the complete game below as implemented.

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

`GAMES/BREAKOUT.COM` should launch without a user-supplied bitmap and include:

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
src/apps/games/breakout/breakout.c  App lifecycle, scene transitions, resource ownership
src/apps/games/breakout/model.*    Fixed-step physics, collisions, score/lives/levels
src/apps/games/breakout/render.*   VERA updates, HUD, menus, animation
src/apps/games/breakout/audio.*    Bounded PSG effect sequencer and mute
src/apps/games/breakout/assets.h   Generated asset identifiers/layout constants
assets/games/breakout/            Editable original artwork, palettes, levels, sound data
scripts/generate_breakout_assets.ps1  Deterministic asset conversion and validation
tests/games/breakout/             Pure-model tests, scripted inputs, expected state hashes
```

Reuse the current 320x240 4bpp display path initially. Prefer a static playfield
uploaded once, ball/paddle sprites updated each frame, and dirty brick/HUD
updates; never re-upload a 38,400-byte background every frame. Measure bitmap
patch cost against a small tile renderer before adding tile complexity.
Extend `app_vera_gfx.*` only where another app can use the behavior. Current
helpers only configure 8x8 sprites; implement and measure a wider paddle using
multiple sprites or a generalized size-aware sprite helper.

- [ ] Commit editable art and level sources, a palette, and a manifest with
  dimensions, pixel packing, transparency index, lengths, VRAM regions, and
  attribution. Generate all distributable binary assets automatically.
- [ ] Use short filenames such as `BRKBG.BIN`, `BRKSPR.BIN`, `BRKPAL.BIN`,
  `BRKLEVEL.BIN`, and optional `BRKSFX.BIN`. Stage them beside the executable.
- [ ] Validate VERA alignment, non-overlap, sprite count/size, palette indices,
  and exact asset lengths. Record reserved device regions and OS cursor state.
  Do not assume all 128 KiB is freely usable image storage.
- [ ] Load through `app_resource.*`, upload, then release banked copies that
  no longer need to remain resident. Validate manifests and unwind partial loads.
- [ ] Maintain an explicit graphics-session policy: suppress ordinary console
  mirrored console writes while graphics owns VERA; allow a serial-only debug
  path that cannot modify the graphical scene. Restore text/font/palette/cursor and audio on
  exit, and defer error printing until restoration. Simply setting text mode
  does not restore data overwritten by game assets.

## Input And Timing

The common headers and their app-linked implementations must also be usable by
BASIC's device bindings: extend `app_input.h`, `app_vera_gfx.h`, and resource
helpers, then add focused action/session/timing/audio interfaces. An optional
`app_media.h` can group includes without becoming a monolithic driver. Expose
general drawing/input primitives separately from Breakout-specific actions so
an original Gorilla-style BASIC game can use them too. First complete Ctrl-C
and isolate the current VERA PSG/amplifier issue before claiming sound works.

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
Choose a provisional 60 Hz target and measure worst-case frames on both CPUs;
allow rendering at a lower cadence while preserving simulation speed. Bound
catch-up steps, pause time on menus, and avoid CPU-speed-dependent busy delays.
Prefer verified VERA frame/status polling with a timeout initially; resident
interrupts are a separate planned feature and must not be enabled speculatively.

For collision, test walls, paddle edges, brick corners, and multiple hits in one
step. Use bounded substeps or swept collision to prevent tunneling at maximum
ball speed. Define deterministic contact ordering and paddle bounce angles so
the ball cannot get stuck in repeated overlap or nearly horizontal motion.

## Delivery Tasks And Acceptance

1. [ ] Prototype the pure C model with placeholder geometry; compile a guest
   sprite/paddle slice on both targets and record code/BSS/stack/frame budget.
2. [ ] Implement complete collision, scoring, five levels, serve/lives, win/loss,
   and deterministic replay with a fixed seed.
3. [ ] Finish all three control paths, menus, pause/restart/quit, and serial
   fallback; test held controls, button edges, mouse sign/clamping, and overflow.
4. [ ] Build original final assets and effects; replace every placeholder and
   integrate generation/staging in the existing make targets for both CPUs.
5. [ ] Add Ctrl-C checkpoints and a single cleanup path covering normal exit,
   missing assets, allocation/upload failure, and input loss. Release owned
   banks and restore the shell display/audio without clobbering OS state.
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

Questions: Is Breakout the preferred first release? What are the actual CPU
clocks and minimum acceptable frame rate? Should mouse movement be relative
only, or have adjustable sensitivity? Are sound hardware and mouse present on
both target boards? Should high scores persist? Default to Breakout, adjustable
relative mouse input, optional sound capability, and session-only best score.
