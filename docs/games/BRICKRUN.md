# BRICK RUN: standalone game candidate

Started 2026-12-03 after hardware acceptance of the shared PSG services
(commit `ba49f6c`). `GAMES/BRICKRUN.COM` is an original brick breaker built as a
native C application for both CPUs. `GAME.COM` remains the diagnostic; BASIC
and its overlays are not dependencies. This is the first playable candidate,
not a claim that all complete-game release gates are closed.

## Responsiveness follow-up (2026-12-03)

The user reports initial gameplay/sound and keyboard/SNES operation working on
6502. Reported menu/mute full redraws, ball-shaped cursor flicker, contact pauses
and jittery mouse movement drove this follow-up. The user now confirms those
fixes on 6502 and reports the mouse pacing follow-up is much better, with
useful sensitivity adjustment. A menu-pointer image leaking into gameplay was
then found and fixed. The user now validates the mouse fix on 6502 and the
full game with the mouse fix on Z80. This hardware feedback batch is complete;
no repeat of its checks is requested.

- Selection changes repaint only two marker characters; held navigation has a
  delayed repeat. Entering a different scene still paints that scene normally.
- M changes only the sound indicator, preserving the field and sprites.
- Menu pointer art is now an arrow, with cached position/visibility. Hovering
  over another item no longer clears/hides/recreates the pointer.
- Contacts redraw only damaged bricks and changed number digits. Static HUD
  labels/instructions stay untouched. Bounded bulk DATA0 fills reuse the
  existing bus transports and safe unindexed 6502 store policy.
- Mouse reports feed a fractional target, catching up at at most eight pixels
  per step. Switching from keyboard/SNES realigns that target. Vertical-only
  motion does not steal paddle ownership. Fractional counts accumulate rather
  than being discarded, and there is no multiply overflow on large deltas.

The old muted/unmuted contact profiles had essentially identical stalls:
repainting, rather than a blocking PSG sequence, dominated. The subsequent mouse
fix services at most four events during the frame wait, checking VSYNC between
transactions. The shared `app_frame_next` consumes a pending deadline rather
than clearing one crossed during input/rendering. Already-pending frames still
give the event consumer an opportunity. Empty reads stop polling for that wait;
short dirty paints do not poll per row. Long transitions retain input/Ctrl-C
checkpoints. Changed sprites use the shared position-only setter; unchanged
positions and image/format attributes are not rewritten every frame.

| Controlled contact, simulated 10 MHz | Initial candidate | First redraw fix |
| --- | ---: | ---: |
| 6502 wall, sound on | 285.6 ms | 16.8 ms |
| 6502 wall, muted | 285.6 ms | 16.7 ms |
| 6502 brick | 285.6 ms | 16.9 ms |
| Z80 wall, sound on | 571.0 ms | 16.8 ms |
| Z80 wall, muted | 571.4 ms | 16.8 ms |
| Z80 brick | 588.0 ms | 33.6 ms |

Current representative play samples reach 60 steps/second on both emulated
CPUs. These are bounded workloads, not hardware or worst-case guarantees.
The mouse follow-up adds one-second moving-ball probes at 80 and 100 mouse
reports/second: both CPUs produce 59 steps, finish with no queued packet, and
deliver the exact expected paddle displacement after settling. The fixture
models the installed ATtiny's accumulation of unserved relative counts; it does
not change the emulator or discard motion. A raw uncoalesced 80-Hz probe had
nine pending packets after one second on 6502: link capacity is a real limit,
not a reason to drop input. Physical mouse smoothness was subsequently accepted on both boards.
Controlled brick intervals now measure about 16.9 ms on 6502 and 18.6 ms on
Z80; both contact probes enforce a 22-ms bound. These bounded probes do not
establish a worst-case or missed-frame guarantee.
[Cycle profiles](BRICKRUN_PROFILE.csv) include hashes and source logs.
The baseline was an initially staged, uncommitted prototype: local frozen
COM/map files are under output/tests/brickrun-responsive/baseline, not Git.
Its exact source version cannot be reconstructed from a historical commit;
the updated candidate is reproducible from the maintained source/generator.

The staged matching BRICKRUN.COM files are hardware-validated for this batch.
No further manual checks are pending for the responsiveness/mouse fixes.

## Play

Follow-up: entering play with an active mouse pointer previously allowed the
last menu iteration to overwrite the ball image. Pointer rendering is now
guarded by the current scene; both-CPU guest checks enter Play by mouse and
verify the arrow-to-ball image handoff. The current hardware validation closes
this fix together with the vertical-direction preference change.

Vertical menu mouse movement is now reversed at the user's request. This is a
BRICKRUN preference; raw OS input and horizontal paddle movement are unchanged.
Both-CPU guest checks verify signed Y reports move the pointer in opposite
screen directions and return it to its starting position.

[Shared saved settings](GAME_SETTINGS.md) supply common/per-game mouse gain/inversion and keyboard/SNES speeds at startup. GAMECFG changes saved defaults; brackets still change only this session. Code defaults remain mouse 1/4, keyboard/SNES 5 pixels per step and reversed menu Y. Saved defaults/reset are accepted on both boards.

Copy only `output/sd/<cpu>/GAMES/BRICKRUN.COM` to the matching board's `GAMES`
folder. Art, palette, levels and sounds are embedded; there are no other runtime
files or downloads. No BASIC, SYSTEM.BIN, ROM or ATtiny update is required.

```text
GAMES/BRICKRUN
```

| Action | Keyboard / serial | Mouse | SNES port 1 |
| --- | --- | --- | --- |
| Move paddle | A/D or arrows | Horizontal movement | D-pad left/right |
| Select menu item | W/S or up/down | Move pointer over item | D-pad up/down |
| Confirm / serve | Space/Enter | Left click | A/B |
| Pause / resume | P | Right click | Start |
| Quit | Q/Escape opens confirmation | Choose Quit from pause menu | Select opens confirmation |
| Sound | M toggles mute | Keyboard M | Keyboard M |

Serial characters provide bounded movement impulses; physical held keys keep
moving until release. The last active movement device owns the paddle. Mouse
sensitivity is shown as `MOUSE 1/4` through `MOUSE 4/4` on every screen. Use
`[` and `]` for 0.25, 0.5, 0.75 and 1 pixel per count; default is 1/4.
Three `]` presses reach maximum from default, and three `[` presses return to
minimum. Further presses at a limit do nothing; the indicator never wraps.
Ctrl-C always exits directly, including
during initial drawing. Ordinary Quit asks for confirmation; choose Yes to exit.
Input loss clears retained controls through the shared input service and pauses
active play. No stale held direction should survive it.

There are five original layouts, three lives, ten points per brick contact,
multi-hit bricks and increasing vertical ball speed. Session best survives
restart/title transitions and resets when the application exits. A ball waiting
above the paddle needs a serve action. Pause offers resume, restart and quit;
game over/victory offer play again, title and quit.

## Implementation map

- [Controller](../../src/apps/games/brickrun/brickrun.c): lifecycle, menus, input
  ownership, sound selection and the single exit/cleanup path.
- [Model](../../src/apps/games/brickrun/model.c): bounded Q4 integer physics, four
  collision substeps per simulation frame, paddle angles, brick damage, levels,
  lives and explicit-field deterministic hash. Geometry constants are shared
  with the renderer in model.h.
- [Renderer](../../src/apps/games/brickrun/render.c): static bitmap field, dirty brick
  and HUD updates, four leased sprites and shared graphics-session cleanup.
- [Editable resources](../../assets/games/brickrun/game.json): original level maps,
  palette and packed-pixel source art. The generator validates five nonempty
  8x5 layouts, sprite dimensions/indices and RGB12 colors, then emits levels.h
  and assets.h. Headers are committed for review and checked for reproducibility.
- [Packed span transport](../../src/apps/common/app_platform_vera_span.c) fills
  fixed board rows. The renderer supplies the edge nibbles on a freshly cleared
  canvas and checks cancellation between rows.

Input state/actions, bank-safe VERA access, bitmap clear/text, sprites, frame
waits, PSG sequencing and graphics restoration use existing SDK services. Short
game-specific sound data/policy stays with the game. The application allocates
no banks or heap. It reads optional settings once at startup; no gameplay SD reads or writes occur.
One bounded event consumer services input inside frame waits and during full
transitions. Short dirty paints leave new events queued for the next step.

Z80 compiler regressions verify contact edges as well as changed coordinates.
Conditional local-byte updates were dropped by the production optimizer in the
first model; instance-owned contact state fixes that case. Retained controller
state is also explicit across callbacks and redraws, with both-CPU pause/resume
guest checks. These choices are not separate per-CPU game implementations.

## Automated checks and budgets

```text
make app_6502_BRICKRUN app_z80_BRICKRUN
make test_brickrun
```

After building the existing emulator core, Windows guest tests can be reproduced
with `scripts/test/test_brickrun.ps1 -Guest`. The generic portable-fixture runner is
also used by the PSG core tests. All object/build products stay under output.

Model fixtures run with cc65/sim65 and production Z80 code in z88dk-ticks. They
check serve/clamping, walls, paddle center/edges, multi-hit damage, no immediate
duplicate damage, all five final-brick transitions, victory, all lost lives and
a 5,000-call deterministic trace (hash 20327). Rectangle fixtures inspect every
pixel/guard for odd/even endpoints, full-surface fill, bounds and cancellation.

The unchanged emulator core runs real ROM/OS/COM code for UI/input tests. Coverage
includes title/help, held/released keyboard, serial impulse, signed mouse motion,
SNES movement, serve, pause/resume, input-loss pause, restart, mute, confirmed
quit, shell/cursor/audio restoration and repeated launch/Ctrl-C. Screenshots and
logs are generated under `output/tests/brickrun-*` and `output/brickrun-*`.
The [results](BRICKRUN_RESULTS.csv) and [hash manifest](BRICKRUN_MANIFEST.csv) identify the staged candidate.

Initial pre-fix play sample at simulated 10 MHz: 49 simulation steps/second on
6502, 31 on Z80. These are one emulator workload, not physical timings or a
worst-case guarantee. The current loop advances once per completed frame wait;
missed video frames slow simulation. Matching physics for equal step counts is
tested; equal wall-clock game speed under overload is not delivered. Do not call
this a verified 60 Hz game. The [bounded pacing report](../completed/games/BRICKRUN_PACING.md)
now measures input, physics, dirty/HUD rendering and audio separately and defines
the retained missed-frame policy. Strict worst-case wall-clock pacing remains open.

## Hardware validation for this batch

User report: mouse fixes validated on 6502; full game with mouse fixes validated
on Z80. Earlier 6502 gameplay, menu/mute/contact and mouse pacing feedback is
also recorded in the results ledger. No further hardware test is requested for
this batch. This report does not quantify worst-case FPS or independently
establish exhaustive corner-contact and all-layout difficulty coverage.

## Still open before the complete-game milestone closes

- [x] Profile frame phases, define bounded missed-frame behavior and gate the
  sampled workloads on both CPUs; see the pacing report.
- [x] Enforce tighter sampled pacing gates across heavy contacts/input. The
  [release measurements](BRICKRUN_RELEASE.md) cover all 40 contacts and the
  combined input/carry/gap case. Physical pacing needs a play check.
- [x] Close this batch's physical gameplay/mouse validation on both boards.
- [x] Extend corner/multiple-contact/max-speed collision stress and replay
  coverage on both production compilers; see the bounded hardening evidence below.
- [ ] Review difficulty, serve angles, lives and all five layouts through actual
  play, including full victory/game-over/restart flow.
- [ ] Record final code/BSS/stack/cycle margins, accepted screenshots/controls,
  exact package hashes and physical results before marking the game complete.

The [delivery plan](GAME_PLAN.md) retains the larger completion boundary.
MOD/PCM playback, other games, persistent scores and a level editor remain
separate projects. Ongoing performance, memory and reuse review applies here too.

Current executable sizes: 19,289 bytes (6502), 17,810 (Z80). Code+BSS gates pass
with the existing 512-byte C-stack reserve. Frame/scene stack sampling and fresh
before/after sizes are in the release measurements; startup/cleanup and every possible
input path are not claimed as an exhaustive runtime stack bound.

These lessons are required for subsequent games in
[GAME_DEVELOPMENT](GAME_DEVELOPMENT.md), linked from DEVELOPMENT, CODEX_NOTES
and the SDK.

## Bounded hardening and settings follow-up

Both production compilers pass maximum-speed contacts across all 40 brick cells,
side normals, narrow gaps, simultaneous wall/top contact and exact paddle edges.
A bounded paddle bot clears all five layouts through normal simulation in
32,354 steps with three lives, score 2460 and final hash 32403. The old replay
hash remains 20327. This verifies reachable completion, not subjective difficulty.

The unchanged emulator runs real COMs: idle play reaches 60 steps per simulated
second; coalesced 80/100-Hz mouse traffic reaches 59 with exact displacement and
an empty queue after settling. Warm wall intervals are 16.8 ms on both CPUs;
brick intervals are 16.8/18.6 ms. Contact probes enforce 22 ms at simulated
10 MHz. First samples depend on pending-frame phase. These bounded measurements
do not promise worst-case 60-Hz wall-clock pacing; overload can slow simulation.
See output/brickrun-hardening-tests.log for final phase costs and test evidence.

Unused line/circle drawing and replay hashing are excluded from the native link.
Capturing only the 16 modified palette entries saves 480 bytes of session RAM;
full palette restoration is verified. Other SDK consumers retain the 256-entry
default. Settings, failure/reset/inversion and exact keyboard/SNES speeds pass
both native guests in output/game-settings-acceptance.log. The [saved-default check](GAME_SETTINGS.md) is accepted on both boards.
