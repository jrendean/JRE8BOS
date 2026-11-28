# Work status and completion boundaries

Reviewed 2026-11-28. This index reconciles older checklists with current code.
Detailed plans remain design references; unchecked historical prototype tasks
do not establish that shipped code is missing. Record hardware acceptance
separately from automated tests.

## Current sequence

Mouse/wheel recovery is hardware-accepted on both CPUs. Z80 RTC detection is
also restored; the RTC is currently attached only to Z80.

## Current physical investigations

- [x] Restore mouse movement/buttons/wheel reporting on both Z80 and 6502:
  user confirms both work after flashing the main ATtiny HEX, 2026-11-28.
  Standard RX no longer depends on the startup-ACK confirmation flag.
- [x] Wheel negotiation and input hardware-accepted on both current CPUs,
  2026-11-28: D0=1F, D1=F4, D2=FA, D3=00 and D9=03. The transcript shows
  positive/negative wheel events, movement and right/left/middle press/release.
  Initial RX=000A/edges=006E and later RX=00B2/edges=07A6 each contain exactly
  eleven receive edges per assembled byte. Accepted image:
  `input_adapter_attiny861a.hex` (3,924 flash bytes), promoted byte-for-byte
  from the tested wheel_txfix image. The TX fix
  sets bits during clock-low and returns RX ownership at ACK-low; the saved old
  transmitter fails the same device-side signal test.
- [x] Both-CPU acceptance confirmed by the user after flashing the main image.
  Wheel support is now the main/default build;
  `ATTINY_MOUSE_WHEEL=0` selects the standard-only alternative.
- [ ] Confirm repeated VERA reads on both CPUs: user-reported bytes are
  `56 30 9C 01`, numerically 48.156.1. Exact firmware identity remains open
  because the minor byte differs from inspected upstream 48.0.1.
- [x] Z80 RTC detection restored, 2026-11-28: user reports RTC working again
  after inspecting the wiring and suspects the PB1 SDA-drive and PC2 SDA-sense
  wires had been swapped. Cause is suspected, not independently confirmed.
  Correct roles: PB1 drives the 74LS07 input; PC2 senses the actual SDA bus.
  RTC software is unchanged. Only Z80 currently has an RTC attached; current
  6502 absence is expected. This closes the detection report without implying
  fresh battery-retention or FAT timestamp regression tests were performed.
## Editor precursor

- [ ] VI.COM: a small vi-like modal ASCII editor, potentially preceding EDIT.COM.
  Start with normal/insert modes, Escape, h/j/k/l, basic insert/delete and
  :w/:q/:q!/:wq with dirty-buffer protection for one 8.3 file. Share a bounded
  source buffer/file backend with EDIT; measure both CPU budgets before choosing
  the document limit.

## In-system device programming investigation

- [ ] Investigate programming the ATtiny, GALs and memory CPLD in situ from an
  application on each current CPU system (6502 and Z80), avoiding chip removal.
  Reuse a portable app-level contract with platform GPIO backends where feasible.
- [ ] Inventory exact parts and their programming protocols, voltage requirements,
  readback/signature/fuse support and source formats (for example HEX, JED, SVF).
  Determine which targets support direct ISP/JTAG and which need additional
  programming hardware; do not assume all GALs support serial in-system updates.
- [ ] Specify headers, reset control, signal sharing/isolation and any buffers,
  level conversion or programming-voltage generation needed on existing boards.
  Check how the ATtiny ISP pins overlap the current host interface.
- [ ] Determine whether the CPU can continue executing while its active address
  decoder or memory CPLD is erased/reconfigured. If not, evaluate an independent
  programming helper or isolated programming path rather than promising a purely
  software implementation on the running CPU.
- [ ] Prototype identify/read/verify before erase/write, then define app-driven
  programming, verification, reset/restart and recovery after a failed update.
  Measure code/RAM/timing on both CPUs and document when the external programmer
  is still required. Close the investigation with a per-device feasibility result,
  concrete wiring/BOM and implementation milestones; it does not itself commit
  every device to a supported flashing application.

## Planned software sequence

Main-image promotion: `make test_input` passes both profiles and the TX signal
checks. The main/default build enables wheels and its HEX SHA-256 matches the
accepted wheel image: `F2ACA49029403A7AB7E53A1DD595DD7C0C061960EB3C7DF0B610854DFDE9DA8D`.
Four superseded diagnostic HEX copies were removed after the match. The main
HEX is the only remaining HEX under output/attiny. Standard-only builds remain
available with ATTINY_MOUSE_WHEEL=0; physical acceptance now covers both CPUs.

1. Reconcile this index and stale status statements.
2. Implement wheel-mouse firmware, transport, diagnostics and tests.
3. Complete the bounded cooperative Ctrl-C software follow-up.
4. Implement reusable app-linked capabilities, input, timing and graphics services.
5. Consume those services in BASIC, EDIT and the first complete game.

Emulator feature development remains paused; existing builds may test guests.

## Current implementation checkpoint

- Step 1 complete: completion boundaries and stale BASIC/emulator/input/Ctrl-C
  status reconciled. Historical design checklists are explicitly distinguished.
- Step 2 complete: wheel negotiation/decoding, resident event admission, INPUT
  diagnostics and production firmware tests, with user hardware acceptance on
  both Z80 and 6502 after flashing the main image. Matching firmware also adds
  raw held-key events and overflow notification for step 4.
- Step 3 complete, 2026-11-28: user accepts the focused Ctrl-C examples on both
  CPUs, including serial/PS2 delivery, TYPE/HEXDUMP/procedural-VERA cancellation,
  shell/display recovery and a fresh SD-reading launch. Production-entry cleanup
  tests also pass on both compilers. See the accepted checklist in
  [CTRL_C_PLAN.md](CTRL_C_PLAN.md#close-the-current-follow-up-milestone).
  Exact latency/adverse-I/O stress and future app adoption are separate follow-ups.
- Step 4 initial shared slice implemented and consumed by GAME: declared board
  capabilities, retained input/actions, bounded frame polling, protected display
  cleanup, raw PSG control and optional UART-only debug output. See
  [APP_MEDIA.md](APP_MEDIA.md) for contracts, limits and test commands.
  Follow-up shared-input slice: GAME now uses common action mapping for held
  keyboard/SNES and serial impulses, mouse/wheel controls and safe bounded
  coordinates. Input-loss status is explicit and releases stale controls.
  User reports the updated controls work overall on both physical CPUs,
  2026-11-28. Mouse motion is somewhat choppy, and single keyboard presses work
  better on 6502 than Z80; these responsiveness issues remain open below.
  Product-specific BASIC/editor bindings remain separate work.
- Step 5 remains future product work: BASIC device bindings, standalone EDIT
  and the complete game consume/extend these services in measured slices.

## Completion criteria

| Area | Required milestone | Separate follow-ups |
| --- | --- | --- |
| 1. BASIC | Documented portable language profile, numeric behavior, shared device bindings, examples, cleanup tests and both-CPU hardware acceptance | Structured-language expansion, dialect emulation and larger/dynamic strings |
| 2. Shared services | App-linked capabilities, retained input, bounded timing and graphics/audio cleanup, consumed by an existing app, with both-CPU size/test evidence | More profiles/APIs only for demonstrated consumers |
| 3. Complete game | Five-level original brick breaker, three controls, menus, effects/mute, model tests, assets, cleanup and physical acceptance | Second game, persistent scores, multiplayer, level editor |
| 4. EDIT | One 8.3 ASCII file, VERA UI, keyboard editing, dirty state, full save, 64 KiB banked limit, clean return | Multiple buffers, larger files, search, IDE |
| 5. VERA | Firmware observations, confirmed audio path, both-CPU procedure, disposition of retained transfer faults | Fast streaming and deeper graphics demos |
| 6. Ctrl-C | TYPE/HEXDUMP and long VERA checkpoints, defined cleanup, automated interruption/failure tests, reproducible physical stress/latency checks | Mid-file COPY/MOVE cancellation, shell Ctrl-C, rollback, asynchronous termination |
| 7. Filesystem/shell | Separate milestones for errors, write handles and command options | LFN, random writes/truncate, automatic media changes, more drives, batch/redirection/pipes, compatibility shims |
| 8. Memory/build/portability | Preserve gates/reserve; measured portability/refactor milestone before each port | Continuous maintenance never permanently completes; new loaders/caches require their own measured proposal |
| 9. Wheel input | Wheel negotiation with standard fallback, decoding/transport, diagnostics and firmware/host tests | Explicit physical mouse/board acceptance; hotplug, layouts and other protocols |
| 10. Emulator | Resume only on request; PAUSED.md and ACCURACY.md define remaining features/evidence | Functional boot exists; full timing accuracy remains open |
| 11. Hardware/ports/IRQs | Separate backplane, per-CPU and interrupt milestones with existing acceptance plans | This multi-project area is not one quick task |

## Reconciled completed baseline

- Both CPUs: staged boot, data banking, RTC/FAT timestamps, shell editing,
  serial/adapter app events, GAME verification and COPY/MOVE file-boundary
  cancellation have accepted hardware baseline notes.
- BASIC: direct/numbered execution, ASCII SAVE/LOAD, banked source, FOR/GOSUB,
  integer INPUT/DATA/arrays, scalar strings/functions, string comparisons/arrays
  and MID$ assignment exist. First overlay-load optimization is complete.
  Newer BASIC physical acceptance and stack/timing measurements remain open.
- Emulator: both CPU boots, initial devices, desktop/settings, graphics/audio
  models and polling diagnostics exist; older skeleton/boot checklists are
  historical. Feature work remains paused.
- Resident non-console adapter events already exist through input_poll.

## Evidence policy

Completed-plan organization, 2026-11-28: 6502 minimal bring-up, ATtiny input
adapter, keyboard interface, SNES wiring and the now-restored RTC plan moved to
[docs/completed/](completed/README.md), with inbound links updated. In-system programming is a separate new
investigation and does not reopen the delivered adapter-input milestone.

2026-11-28 software validation: `make test`, the added both-compiler
TYPE/HEXDUMP/VERA cleanup cases, `make attiny_input_adapter`, full 6502/Z80
builds and memory validation pass. Staged SD trees are regenerated. Current
resident images are 31,685 bytes (6502: 315 bytes reserve) and 26,376 bytes
(Z80: 3,072 bytes sector-rounded reserve). The wheel event validator adds
4/7 resident bytes respectively; shared media services stay app-linked.
After shared-input and responsiveness changes, GAME images are 9,631/8,160 bytes (6502/Z80);
resident image hashes remain unchanged. The AVR flash image is 3,924 of 8,192 bytes.
The shared-input follow-up passes both-compiler media/control suites, both GAME
builds, memory validation, all 11 native host tests and both-CPU guest checks
for mouse/wheel, held-key release and input-loss recovery. Updated GAME.COM
files are staged under output/sd. User reports overall functional acceptance
on both physical CPUs, 2026-11-28, with the responsiveness qualifications below.
Both staged images pass unchanged-ROM shell, DIR, DATE and BANK VERIFY checks,
plus VERA diagnostics and GAME /verify input/display/cleanup acceptance at
simulated 10 MHz. Initial GAME frame hashes match across CPUs; read-only SD
bases remain unchanged. The boot smoke fixture now derives its root-entry
expectation from staging instead of assuming five entries (BASIC adds a sixth).
No emulator device features were resumed; desktop smoke's separate fixed-count
limitation remains in the paused backlog.

## Input responsiveness follow-up

- [x] Remove a demonstrated source of batched mouse updates: GAME now polls
  input during the frame wait and presents immediately afterward, rather than
  adding eight slow adapter reads after waiting. Each step is bounded to eight
  events and 4,096 status polls. The old extra timeout busy delay is removed.
  A modeled slow-read regression requires intermediate sprite updates.
  Host-adapter electrical delays and resident transport remain unchanged.
  Both-CPU guest checks also pass a four-packet mouse burst, requiring the
  first intermediate position while later packets are still queued.
- [x] Preserve short directional presses in the shared action mapper. Raw
  down/up pairs and character/navigation impulses latch for the current step,
  even if an unrelated character follows. The next step clears the impulse
  while retaining genuinely held keys. Both-compiler regressions cover this.
  Media/control suites, both GAME builds, memory validation, 11 native host
  tests and both-CPU guest input/display/cleanup checks pass for this revision.
- [x] Revised GAME accepted for the current milestone, 2026-11-28: user reports
  it seems better after the both-CPU hardware comparison and agrees to defer
  further tightening. The prior build worked overall but had choppy mouse
  motion and weaker single-key response on Z80. Further responsiveness tuning
  remains optional; no exact latency or frame-rate measurements are claimed.

Track software implementation, automated acceptance and physical acceptance
individually. Host tests do not prove electrical timing, amplifier output,
physical mouse compatibility or board cancellation latency. Optional follow-ups
do not prevent closure of a bounded milestone.
