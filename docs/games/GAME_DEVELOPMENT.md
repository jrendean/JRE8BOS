# Developing native games

Apply these rules to every game from its first build. BRICKRUN's hardware
feedback exposed the failures these rules prevent. Use the [SDK](../SDK.md) and
[contributor workflow](../CONTRIBUTOR_GUIDE.md). Native `<name>.COM` games do not
depend on BASIC.

## Rendering and resources

- Draw a full screen only at setup or scene transitions. During play, redraw
  affected regions and changed HUD digits. Menu movement changes only the old
  and new markers. Mute and sensitivity change only their indicators. A
  collision, launch or sound toggle must not clear the screen.
- Cache unchanged sprite visibility/attributes where useful. Give menus their
  own pointer image and hotspot; do not expose a gameplay ball as the pointer.
  After a scene transition, stop the previous scene's rendering immediately.
  Test mouse-driven menu confirmation: shared sprite slots must retain their
  new image/format, even when ordinary frames update positions only.
- Clear VRAM before displaying it. Reuse bulk fill, rectangle, text and sprite
  helpers; document nonoverlapping VRAM allocations.
- Capture and restore owned graphics, cursor and audio on exit, setup failure,
  timeout and Ctrl-C. Stop game sounds when pausing or leaving play.

## Input and timing

- Keep one event consumer. Preserve relative deltas, button edges, device
  handoff and input-loss status until consumed. Do not discard mouse reports
  to pass a timing test.
- Bound input work and observe the video deadline between expensive input
  transactions. A large event-count limit alone is not a time budget. Avoid
  adapter polls per pixel, glyph or rectangle row. Long transitions still need
  cancellation checkpoints. Do not clear an unconsumed frame deadline after
  lengthy input work.
- Define simulation frequency and missed-frame behavior. Profile steady input
  at representative report rates, as well as bursts and idle frames. Record
  backlog, simulation steps, hardware link capacity and CPU cycles on both
  CPUs. Document overload behavior; do not claim an idle FPS result proves
  gameplay pacing under input.
- Preserve fractional mouse motion, clamp safely, bound bursts and align
  targets when changing devices. Show sensitivity and its limits on screen.
- Use shared nonblocking audio. Compare collision timing with sound enabled
  and muted to distinguish audio cost from input or rendering cost.

## Reuse and validation

- Search OS/SDK helpers first. Keep reusable behavior shared and game rules
  local. Prefer portable C and thin CPU transports behind shared interfaces.
  Follow DEVELOPMENT's approval requirement for new assembly.
- Check code/BSS/stack margins. Separate optional bulk helpers when that avoids
  growing unrelated overlays. Review generated side-effecting MMIO accesses.
- Test deterministic models with both production compilers and run native
  guest tests with the existing emulator. Assert returned events and resulting
  state; compiler failures can affect one without the other.
- Verify unchanged pixels survive menu, mute and collision updates. Test
  steady mouse input, held/released controls, device handoff, cancellation and
  restoration. Keep independent test oracles independent of implementation.
- Distinguish emulator evidence from physical acceptance. Request short,
  change-specific hardware sessions, not accumulated historical test suites.
  Keep known limitations and open release gates visible.

See [BRICKRUN](BRICKRUN.md) for the implementation and evidence. It remains a
candidate with open release gates, not proof that every timing goal is met.

## Capture ownership and fresh-state tests

A reduced APP_VERA_SAVE_COLORS prefix requires agreement across all translation units and modification of only that prefix. Keep the SDK default at 256; verify full palette restoration. When testing relaunch, wait for fresh rendering rather than accepting a label retained in VRAM. Reuse shared settings rather than adding per-game formats.
