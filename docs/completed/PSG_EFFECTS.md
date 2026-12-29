# Shared timed PSG effects

Core implemented 2026-12-02; BASIC and native consumers implemented 2026-12-03.
Both production compiler fixtures and focused emulator consumer checks pass.
All four focused hardware checks passed on both 6502 and Z80 by user report (2026-12-03). This bounded timed-effects milestone is complete. Earlier integer BASIC
and initial stereo/mute acceptance remain complete; do not replay their tests.
This app-linked service adds no resident ABI, ROM or firmware requirement.

## Contract

Link `app_psg_effect.c` with the existing `app_vera_audio.c` and VERA transport.
The optional `app_media.h` includes the public `app_psg_effect.h` interface.

- Each caller-owned state sequences one caller-owned channel, 0..15. Multiple
  states can run together on different channels. Direct SOUND/PSG writes must
  not share a channel with an active effect. There is no global allocator.
- A sequence has 1..255 immutable steps. Each supplies a raw frequency, duration
  of 1..65535 units, volume 0..63, waveform byte and stereo route bits.
  Zero volume provides a silent step. The caller retains the array until stop
  or completion; no copy, heap or BASIC context is needed.
- Initialize once, then start. Start validates every step before replacing an
  active effect. Invalid requests preserve both the old state and hardware.
  A valid replacement clears the old owned channel before playing the first step.
- Tick supplies elapsed time in the same units as duration, normally video
  frames. Zero elapsed changes nothing. A note lasts until its exact boundary;
  a late tick skips expired notes and writes only the currently audible note.
  Completion clears the channel. Work is bounded by at most 255 transitions;
  tick never waits for a clock, polls input or acknowledges VSYNC itself.
- Stop is idempotent and clears only the selected channel. Call stop on normal
  exit, error and cancellation before discarding state or releasing ownership.
  The caller owns cancellation/input dispatch and frame-wait failures. Existing
  whole-session PSG cleanup remains a final safety net, not the sequencer's
  normal per-channel stop behavior.

`app_frame_wait` can supply one tick after each successful frame wait. It is a
polling clock, not a guarantee that no physical frames were missed; consumers
must explicitly choose elapsed-time accounting. This first slice adds no IRQ,
background playback, looping, priority arbitration, PCM or song-file parser.

## Validation

Run `scripts/test_psg_effect.ps1`, also included by `scripts/test_media.ps1`
and `make test_media`. The same C fixture runs under cc65/sim65 and production
Z80 code in z88dk-ticks. It uses the production PSG writer with only VERA
transport mocked, checking actual register bytes and preservation of unrelated
channels. Object files stay under `output/tests/psg-effect`.

Coverage includes exact boundaries, zero elapsed, large elapsed values, skipped
notes without transient playback, all 255 steps, maximum 16-bit duration and
frequency, stereo/waveform bytes, silent steps, simultaneous states, replacement
across channels, invalid later steps preserving playback, completion, explicit
stop and restart. Full shared-media regression results are logged under ignored
`output/psg-shared-media-tests.log`; focused results are in
`output/psg-effect-tests.log`. These tests establish logic/register behavior,
not audible or physical timing acceptance.

## Consumers and placement

`app_psg_presets.c` supplies two-step immutable resources: 1 rising pulse
(24 frames), 2 noise hit (12 frames), 3 left/right ping (48 frames).
`EFFECT channel,id` starts one active effect per BASIC session. Starting another
replaces it, including clearing the previous channel. Raw SOUND on that channel
takes over; SOUND on other channels leaves the effect active. MUTE cancels it.
SCREEN 0, normal completion, error, Break and return to Ready cancel it through
the existing device cleanup. Errors do not leave an effect able to restart.

Each successful FRAME wait advances once. POLL and ordinary statements do not
advance effect time; the implementation adds no hidden polling or video-status
acknowledgments. Cooperative timing includes requested frames, not wall time
spent running statements/copying overlays. This limit is explicit in the
[BASIC reference](../basic/BASIC_REFERENCE.md). `SFXDEMO.COM` uses the same core and
resources directly with app_frame_wait, outside the interpreter. It plays four
passes automatically; Ctrl-C has ample time to interrupt it.

Retained device state grows by seven bytes within the existing banked workspace.
CIRCLE dispatch moves to the FILE/media role to recover 6502 device space; the
SDK bitmap implementation stays shared through per-consumer feature selection.
The new SFXCHK includes a yellow circle on blue as that change's physical check.
No stack/bank/source limits change. BASIC private format remains 16, FWRITE 12;
exact module tuples/CRC still require the matching package. Current sizes are
in [APP_OVERLAYS](../sdk/APP_OVERLAYS.md). The device role has only 63 bytes free on
6502, and the string role still has seven; future growth needs measured recovery.
CIRCLE now takes a FILE/media transition and can compete with MEM for their
paired cache. This is a placement tradeoff, not a drawing-speed optimization.

## Focused consumer evidence

`scripts/test_basic_media.ps1` runs the BASIC adapter with both compilers:
frame boundaries, no POLL advancement, raw SOUND takeover/other-channel survival,
replacement, invalid arguments, mute, timeout and cancellation/recovery.
`tests/basic/smoke.ps1 -Case effects,c-effects` uses the unchanged emulator
core to observe all three actual PSG waveforms/routes through the real guest
OS/overlay paths. It checks normal completion, Ctrl-C, error/recovery and
relocated CIRCLE bounds/ownership. Twelve final guest cases (six per CPU) cover effects/native effects, graphics
resources, devices, batching and graphical PRINT. The shared media/language
regressions and both memory gates also pass. Package hashes and bounded guest results are recorded beside this
report in [the manifest](PSG_EFFECTS_MANIFEST.csv) and [results](PSG_EFFECTS_RESULTS.csv). Logs/builds remain
under ignored `output/psg-*` and `output/tests/basic/psg/`.

## Recorded hardware acceptance (passed on both CPUs)

Copy OS/BASIC.COM, OS/BASIC.OVL, OS/BASICDEV.OVL and OS/BASICFIL.OVL from
matching `output/sd/<cpu>`. The other five package files are byte-identical to
the accepted graphics package. The generated manifest identifies the exact
package; normal builds still stage all nine matching BASIC files. Also copy GAMES/SFXDEMO.COM, BASIC/TESTS/SFXCHK.BAS and BASIC/TESTS/SFXBRK.BAS.
No ROM, SYSTEM.BIN or ATtiny update is needed. Use the shared amplifier on one
board at a time, then repeat on the other.

1. `BASIC BASIC/TESTS/SFXCHK.BAS`: no input. Hear a rising pulse, noise hit, then
   left/right pings; a steady tone takes over an effect and then stops. After
   the mute message there must be silence. A yellow circle appears on blue,
   text mode returns and `EFFECT CHECK COMPLETE` prints.
2. `BASIC BASIC/TESTS/SFXBRK.BAS`: repeated left/right pings. Press Ctrl-C at any point;
   expect Break, silence and the shell prompt.
3. `GAMES/SFXDEMO`: no input. Hear the same three presets for four passes, then
   `SFXDEMO complete; channel muted` and the shell prompt in silence.
4. `GAMES/SFXDEMO` again: press Ctrl-C during playback. Expect
   `SFXDEMO stopped; channel muted`, silence and the shell prompt.

All four manual checks above passed on each CPU. They are retained for reference, not recurring requests. Automated
tests cover error/timeout/bounds and the wider graphics/input matrix. +
+of this candidate closes this bounded timed-effects item;
of this candidate closes this bounded timed-effects item; music files, arbitrary
effect resources, autonomous IRQ timing and the complete game remain separate.

MOD player/tracker is recorded separately in [NEXT_WORK](../NEXT_WORK.md). Begin
with playback/mixing, format scope and CPU/RAM/streaming feasibility; tracker
editing follows a reusable player. Local sample files go in `tests/fixtures/mod/local/`; see [the corpus guide](../../tests/fixtures/mod/README.md). It is not part of this PSG core slice.

Sampled effect/cancellation/relocated-circle stack guests pass on both CPUs.
Their minimum observed margins are recorded in the results CSV; this is workload
coverage, not a formal worst-case stack proof. Reproduce focused consumers after
building both BASIC and SFXDEMO targets, then running tests/basic/smoke.ps1
with -Case effects,c-effects. The emulator models themselves are unchanged.
