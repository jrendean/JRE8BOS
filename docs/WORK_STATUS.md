# Work status and completion boundaries

Reviewed 2026-11-28. This index reconciles older checklists with current code.
Detailed plans remain design references; unchecked historical prototype tasks
do not establish that shipped code is missing. Record hardware acceptance
separately from automated tests.

## Current sequence

Mouse/wheel recovery is hardware-accepted on both CPUs. Z80 RTC detection is
also restored; the RTC is currently attached only to Z80.

## Current physical investigations

BASIC input recovery is hardware-accepted on both Z80 and 6502, 2026-11-29.
The latest ATtiny receive-integrity firmware resolves the reported false wheel
events; the user confirms correct operation on both systems.

- [ ] Measure remaining layout/compression alternatives on both CPUs. The
  four-bank service/cache allocation is implemented, so it is no longer an
  open reservation/design task. Compare compression/decompression plus transfer
  time with plain copying, including code bytes saved, scratch/stack needs,
  cold-load versus repeated-swap cost and input-service latency. Change the
  existing layout only where measurements show a benefit.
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

- [x] Initial VI.COM: a small vi-like modal ASCII editor, potentially preceding EDIT.COM.
  Start with normal/insert modes, Escape, h/j/k/l, basic insert/delete and
  :w/:q/:q!/:wq with dirty-buffer protection for one 8.3 file. Share a bounded
  source buffer/file backend with EDIT; measure both CPU budgets before choosing
  the document limit.
  The initial implementation now provides these commands on both CPU builds,
  with a reusable 32,767-byte gap buffer, three RAM banks/two catalog slots,
  VERA/ANSI views and the shared checked FAT writer. See [VI.md](VI.md) for
  deployment, keys and the hardware acceptance procedure. The user accepts the
  edit/save/run workflow and the typing improvement; the tested physical CPU
  was not specified. Both-CPU guest checks pass. This completes the agreed
  initial VI scope, not standalone EDIT.COM or every possible vi feature.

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
  better on 6502 than Z80. The subsequent responsiveness revision is accepted
  below, with further tuning deferred.
- Step 5 BASIC bindings implemented: DEVICE, INKEY$, POLL, STICK/STRIG/MOUSE,
  FRAME, SCREEN/CLS/COLOR/PSET/LINE/CIRCLE/PALETTE and SOUND/MUTE consume the
  shared C services. CAPS.BAS, CONTROLS.BAS and MEDIA.BAS demonstrate them.
  Physical acceptance of this format-12 package is pending. Graphical text,
  sprite/assets, PCM/music, standalone EDIT and the complete game remain
  separate feature slices.

## BASIC shared-service layout

The complete eight-file BASIC packages and CAPS/CONTROLS/MEDIA examples are
staged under `output/sd/6502` and `output/sd/z80`, together with rebuilt GAME
binaries. Both-CPU guest services and module-fault checks, host language tests,
shared media/control regressions and memory validation pass. Staged resident
SYSTEM.BIN hashes match the builds; this update requires no ROM or ATtiny flash.
Physical acceptance of the new BASIC bindings remains pending.

The app-private package now has eight matching files. BASICCTL owns lifecycle,
request scheduling and reporting; BASICDEV owns media state/operations. NEXT
stays in the engine; GOSUB/RETURN execute through BASICIO. The fixed frontend
keeps event/character queues and callbacks. Engine storage callbacks are rebound
on both submit and resume after every overlay switch.

Source remains 32,767 bytes, strings remain 255 bytes, and the 512-byte stack
gate and public OS ABI are unchanged. Both source objects reserve two extra banks
each for private state and validated module caches; the same four catalog
slots suffice. Peak source/array/string use is 14 of 24 app banks. Module copies
reuse fixed 64-byte I/O scratch; saved text, values and mail remain separate.
See [APP_OVERLAYS.md](APP_OVERLAYS.md) for cache offsets and measured regions.

The input/frame/graphics/audio backend has both-compiler tests for bounds,
normal cleanup, Ctrl-C, missing VSYNC and failed saved-state transfers. Core
sim65/native fixtures and guest storage/flow/module-fault checks are retained.
Both guests pass polled SNES/mouse/wheel input, INKEY$, input-loss recovery,
bitmap rendering, sound cleanup, Ctrl-C and subsequent edit/run recovery.
Missing/corrupt control/device modules and existing module-fault checks pass.
Physical verification remains required and is not implied by emulator results.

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

## BASIC input performance investigation

Physical Z80 testing exposed seconds between diagnostic PRINT lines and input
loss. The initial unlabelled output and the first replacement example were
inadequate; the corrected example uses numbered IF targets, labelled reports,
reset/quit keys and a movement-sample count (circle net movement can be zero).

Format 12 caches every frequently used module separately, dispatches yields
without repeatedly loading the control module, evaluates common scalar/IF
input queries in the engine, and drains up to eight adapter events per
cancellation checkpoint. The raw queue now has 31 usable entries and POLL
handles up to 32. Resident bank copies use memcpy; fixed 6502 restore uses the
resident bulk reader. Updated SYSTEM.BIN is therefore part of this package;
ROM, ATtiny firmware and public ABI remain unchanged. Source/strings retain
their limits. Eight startup banks, up to fourteen with arrays/strings, leave
ten of the twenty-four application banks free at peak.

The actual CONTROLS example is guest-tested with 50 Hz mouse movement and
requires exact accumulated deltas and zero loss. Warm three-PRINT tests require
zero SD reads. These checks establish bounded workloads, not physical mouse
latency or sustained hardware throughput. Physical Z80 re-test remains open.
At simulated 10 MHz, warmed `PRINT 1:PRINT 2:PRINT 3` measured:

| CPU | Previous package | Updated package | SD reads, previous/updated |
| --- | --- | --- | --- |
| 6502 | 8.6977 s | 1.3594 s | 186 / 0 |
| Z80 | 7.7584 s | 2.1838 s | 162 / 0 |

These are guest CPU times, including command handling, rather than host wall
clock or physical-board measurements. Cold CONTROLS banner completion still
measures roughly 3.47 s (6502) / 4.28 s (Z80). Further latency improvement is
open under the memory-layout/compression benchmark TODO. Z80 cache restores
service input between chunks; without this, the 50 Hz burst overflows the
adapter queue despite the other improvements.

Hardware retest: copy root SYSTEM.BIN, all eight matching OS BASIC/writer files
and BASIC/CONTROLS.BAS from the corresponding output/sd tree, then reboot.
Run BASIC BASIC\CONTROLS.BAS. Move slowly in one direction, press Space and
check nonzero movement samples with zero loss. R resets; repeat with a circle,
wheel or held mouse/SNES button, then Space. A circle may have zero net X/Y.
Q exits; Ctrl-C should also stop the program. No firmware flashing is required.

## Z80 BASIC hardware input-loss follow-up

The user reports two CONTROLS reports with movement samples zero and loss
counts 1 then 2. This supersedes the earlier expectation of physical acceptance;
the 20-report/50 Hz guest burst did not cover sustained input or cold loads.
The user confirms a 10 MHz Z80, matching the guest timing profile.

The original resident reader measures about 848,000-849,000 cycles per warm
packet (84.8-84.9 ms), below the firmware's negotiated 80 reports/second.
The revised Z80 clock/setup waits measure 97,000-105,000 cycles per packet
(9.7-10.5 ms). This is CPU/model timing, not an electrical ATtiny timing test.
6502 retains its 32-read clock delays and eight setup waits. No AVR image or
fuse change is included. Z80 INPUT.COM is rebuilt with the same host reader.

The fixed Z80 BASIC frontend now accumulates signed mouse X/Y/wheel deltas
rather than filling its raw queue with every motion packet. Button/SNES/key
messages retain the raw queue. Bounded POLL emits pending motion in signed-byte
chunks, and actual queue/arithmetic loss remains visible. Cache restores,
cold SD code reads and CRC loops all service input. Physical acceptance of
these changes remains pending; host tests cannot validate AVR edge response.
The existing four-bank cache allocation is implemented; only unmeasured
layout/compression alternatives remain in that TODO.

Validation passes: Z80 transport timing, actual CONTROLS cold-start and 600
signed motion reports at 80 Hz with wheel/buttons, shared BASIC services and
cleanup, corrupt string/device modules and old engine rejection; 6502 services
and both memory gates pass. The arithmetic fixture covers both signed limits
and genuine-loss reset. Updated Z80 SYSTEM.BIN, BASIC.COM and INPUT.COM are
staged under output/sd/z80. Hardware acceptance remains pending.

Servicing cold reads in 512-byte chunks increases FAT traversal work: the
current first CONTROLS banner measures 7.37 simulated seconds / 404 SD reads.
This trades startup speed for continuous input servicing; the earlier whole-
payload read left the adapter unserviced. Startup speed remains a limitation.
The passing 80 Hz test follows the firmware's actual 200/100/80 negotiation;
125 Hz still exceeds measured host throughput and is not a passing claim.

## Input freeze after initial BASIC sample

The user reports repeated identical movement totals/sample counts with zero
loss, then confirms INPUT WATCH also stops receiving all adapter events until
a power cycle. This places the failure below BASIC; the exact physical frame
error trigger is not independently captured. Inspection found that four bad
message types permanently disabled the resident adapter path without reporting
loss. It now publishes INPUT_LOST for malformed frames and retries after a
bounded counter cooldown, preserving serial cancellation and recovering without
reboot when valid frames resume. No new RAM state or public ABI was required.

The private Z80 byte reader now uses calibrated assembly clock phases above
120 us at 10 MHz, preserving the C API and other PPI bits. It removes per-bit
C overhead so conservative pulse timing still serves the negotiated 80 Hz
stream. Both resident SYSTEM.BIN and INPUT.COM link that backend. Firmware and
6502 clock-wait counts remain unchanged. Physical timing acceptance is pending.

CONTROLS adds POLLS beside movement samples and labels totals as cumulative.
Regression checks multiple reports without resetting: movement changes, idle
totals remain stable, and POLLS increases. The 600-report/cold-load test passes;
four malformed frames followed by valid movement recover on both CPU models.
Control routing and both memory gates pass. Z80 services/cleanup also pass.
Startup speed remains a limitation; no additional startup-speed claim is made.

## ATtiny transaction-lifetime race

The next hardware report has POLLS 1/3/5 and loss 1/3/5, with no motion samples;
raw INPUT reads outside BASIC still return valid mouse messages. This disproves
an interpreter loop freeze and points to rapid/batched input handling. The exact
on-wire cause remains unmeasured. A production firmware regression independently
reproduces premature idle after the 32nd clock while LATCH remains high. That
allows background SNES polling (or deferred mouse retry) before the transaction
has ended, potentially hiding the low/rising LATCH edges of the next read.

The firmware now keeps host_active set after the last bit until LATCH falls
(or the existing transaction timeout expires). Tests verify every bit of two
back-to-back packets and the active/idle boundary; the new assertion fails
against the previous firmware and passes after the fix. Both standard/wheel
profiles, keyboard/mouse decoding and PS/2 transmit tests pass. The main AVR
image builds within its 8 KiB gate. Physical acceptance remains open.

Updated output/attiny/input_adapter_attiny861a.hex SHA256:
84FB3B80837C1AB26AA157D23C6FF85A30C15CA6765E3AC784B129DC9F82B8E2
Flash the Z80 adapter first, power-cycle the adapter/mouse/computer, and rerun
the existing CONTROLS example with short one-direction movements and Space.
Require advancing movement samples, zero loss, and working INPUT WATCH after
exit. This firmware fix requires no new SD files or fuse settings.

## 2026-11-29: distinguish persistent BASIC loss sources

Hardware still reports loss on every POLL after the ATtiny latch-lifetime fix,
while INPUT WATCH/raw INPUT continue receiving movement afterward. The firmware
invariant fix did not resolve this physical symptom. Do not mark it accepted.
POLL stops at its first loss marker, so queued loss markers may explain a run
of empty samples; the source of those markers is not yet established.

A temporary Z80 frontend build (-FrontendOnly -InputDiagnostics) identifies
adapter overflow, malformed frame types, raw/character queue overflow and
motion-accumulator overflow. It announces BASIC input diagnostics and avoids
writing diagnostic text in graphics mode. The matching kernel emits host status
E0 with the rejected type in value_hi, followed by the unchanged INPUT_LOST
status; existing clients still receive the canonical loss marker. Routing tests
cover all 256 type values, ordered loss delivery, cooldown recovery and UART
cancellation. Diagnostic guest checks distinguish injected malformed frames from
adapter loss; services/cleanup pass. Firmware is unchanged for this diagnostic.

Z80 diagnostic frontend: payload 3994, BSS 687, end $3F49. The standard build
remains selected by omitting InputDiagnostics. Updated diagnostic BASIC.COM and
matching SYSTEM.BIN are staged in output/sd/z80. Copy both, reboot, run CONTROLS
and collect the BASIC input: source labels. This build is diagnostic evidence,
not a claim of hardware recovery. No additional firmware flash is requested.

## 2026-11-29: host IRQ replaces foreground edge polling

The diagnostic transcript shows malformed frame types 60/F0/00/C0/70/80 plus
adapter/event-queue overflows. 60 and C0 are shifted forms of mouse type 30,
consistent with lost/late edge recognition; this is evidence of framing loss,
not an interpreter snapshot cache. Overflow can follow the transport failure.

Host LATCH/CLOCK now trigger PCINT8/9 and are serviced first in the existing
ISR. The foreground no longer recognizes edges. Host shared fields are volatile;
queue pushes and complete READY publication are atomic against ISR consumption.
A separate protected foreground timeout handles stalled transactions. Pin maps,
wire format, wheel negotiation, fuses and host clock delays are unchanged.

The new enabled-mask/ISR regression fails on the previous firmware with the
foreground unscheduled, then passes with all bits of two packets, latch lifetime,
interrupt-enable preservation, timeout and restart checked. All input fixtures
pass for standard/wheel profiles, including PS/2 TX/ACK. The main image builds
at 3964 flash bytes (3962 text + 2 data), BSS 135, within the existing 8 KiB gate.
Physical Z80 acceptance is still pending; prior CPU-only GPIO tests do not run
the AVR foreground scheduler and therefore could not detect this dependency.

Main HEX SHA256: B6FB2D8B7BB9821B9A429C492B1CB1B405BD19988D92810182CC69B9A418923C
Flash the Z80 adapter first, power-cycle adapter/mouse/computer, retain the
current diagnostic SD files, and test one-direction motion followed by Space.
Require nonzero movement, advancing samples, zero loss and no invalid-frame
messages. Test wheel/buttons separately once motion passes.
## 2026-11-29: source-side motion retention and loss-backlog draining

The latest hardware log has no invalid-frame messages, but repeated adapter
overflows and empty BASIC samples. Framing improved in that transcript; BASIC
input is still not hardware-accepted. Production tests now reproduce the two
remaining mechanisms: a 300-report mouse burst overflows the 15-entry FIFO
while the host is busy, and BASIC stops at the first loss marker with valid
motion still queued afterward. Both tests fail before their respective fixes.

Firmware now accumulates signed relative X/Y/wheel totals outside the event
FIFO and sends signed-byte chunks on host reads. Keyboard/button/status events
retain priority/order, and wheel/motion service alternates. READY and F11 retry
checks include pending motion under interrupt protection. Genuine saturation,
RX and non-motion FIFO loss remain visible. The host clock timing is unchanged.
BASIC POLL drains up to 32 events even after a loss, accepting later valid data
while retaining the loss flag for that sample. The next sample clears the flag
when no new loss arrives; held state remains consistent.

Validation passes: both firmware profiles, 300 retained reports with exact
signed totals and priority/READY/IRQ checks, signed overflow boundaries, PS/2
TX, both-compiler BASIC backend loss-backlog tests, both-CPU guest loss-burst
and media/cleanup checks, Z80 600-report CONTROLS test, and both memory gates.
AVR image fits at 4480 flash bytes / BSS 142. Physical confirmation is pending.
Main HEX SHA256: 622F4C25B8F17CF93A965C74FB2F2C8035568CA5F8334A46FBBA333C4C5772C7

Z80 BASIC.COM is byte-identical to the previous diagnostic build. This hardware
retest therefore needs the updated main ATtiny HEX and only OS/BASICDEV.OVL
from output/sd/z80, followed by a full power cycle. For 6502 the staged frontend
and device overlay are paired. Test one-direction movement, stop, tap Space,
and repeat; require advancing movement samples and zero loss. Keep diagnostics
until physical acceptance; do not close this milestone on simulated results.

## 2026-11-29: false wheel events isolated below BASIC

Raw INPUT MOUSE reports wheel +63/+30/-80 during movement without scrolling,
so this corruption is below BASIC. Holding a mouse button through a Space
report registers correctly; the held-button binding is confirmed.

The adapter now prepares complete host packets in the foreground, removing
FIFO/coalescer work from the host ISR. Constant-time PS/2 reception checks odd
parity and stop bits. Receive errors clear partial packets, emit source-specific
STATUS E1 details plus INPUT_LOST, and reinitialize the mouse before resuming
decoding. Diagnostic BASIC.COM labels mouse/keyboard RX errors; flags are
01=parity, 02=stop, 04=timeout, 08=raw receive FIFO full.

Both standard/wheel firmware profiles pass actual ISR serialization interleaved
with PS/2 frames, parity/stop rejection and recovery, movement without invented
wheel data, real scrolling, button state, retained burst totals and PS/2 TX.
Both memory gates pass. Firmware: 4770 flash bytes, BSS 153. Diagnostic Z80
frontend: payload 4094, BSS 687, end $3FAD. Physical acceptance remains pending.
Main HEX SHA256: C1D5C4D52F4F3BE3F1114E3A86DDC8258A06A7B1E8E239A0D624706E21A7189F

For this retest, flash output/attiny/input_adapter_attiny861a.hex and copy
output/sd/z80/OS/BASIC.COM to OS/BASIC.COM. Existing SYSTEM.BIN and BASICDEV.OVL
remain current. Power-cycle adapter/mouse/computer. First move without scrolling
and require advancing movement samples, wheel total zero and loss zero; then
test scrolling. Capture any diagnostic RX error or invalid-frame lines.

Hardware follow-up: the user reports correct operation on both Z80 and 6502
with this revision. BASIC input recovery is hardware-accepted on both systems.
The staged 6502 BASIC build excludes the optional Z80-only input diagnostic
logging. This closes the input investigation, not every remaining BASIC feature.

## BASIC handoff to the editor workstream

Both-CPU input acceptance closes the current BASIC input investigation. The
release Z80 frontend is rebuilt without InputDiagnostics and staged: payload
3658 bytes, BSS 686, end $3DF8. Optional diagnostic source remains available for
future troubleshooting but adds no logging to normal builds. Firmware receive
validation/recovery remains production behavior. Graphical text, sprites/assets,
extended audio and broader BASIC language work remain separate future slices.
Next deliverable: VI.COM with a reusable bounded ASCII buffer, normal/insert
modes, movement/deletion, save/quit commands and dirty-buffer protection.

## VI.COM initial implementation

Implemented the first modal ASCII editor for both CPUs; see [VI.md](VI.md).
The reusable gap buffer holds 32,767 bytes in two banks; a third bank caches
the checked editor overlay so a failed FAT save can resume without rereading
editor code from SD. The fixed context uses two catalog slots overall and
keeps all bank-transfer buffers below $4000. VERA and ANSI serial share a
78x24 view. Normal/insert modes, movement, insertion/deletion, :w/:q/:q!/:wq
and dirty-state protection are present. Undo/search/save-as remain future work.

Both-compiler model fixtures pass capacity, bank-boundary, randomized gap edits
and storage-failure checks. Both-CPU ROM-to-shell guest scenarios pass creating
and running a BASIC program, reopening/saving, discarding changes, CRLF loading,
binary/oversized-file rejection, missing writer recovery, corrupt editor rejection
and catalog exhaustion without releasing existing objects. Both memory gates
pass. File loading uses a 512-byte fixed buffer after the smaller read size
exceeded the Z80 oversized-file test budget. The BASIC frontend builds remain
unchanged after extracting shared overlay build checks; FWRITE is byte-identical.

Matching VI.COM/VI.OVL/FWRITE.OVL and release BASIC.COM are staged in both SD
trees. No new ROM, SYSTEM.BIN or ATtiny update is needed for VI. Hardware
acceptance of this editor is pending; the BASIC/input work was committed as
35c7078 before starting the editor. VI changes remain local for hardware review.

## VI typing responsiveness follow-up

The user accepts the initial edit/save/run steps but reports very slow typing
(CPU not specified). The editor repainted all 22 document rows after every
insertion. Same-line edits now refresh their line; a shadow view emits changed
runs only, including status/command rows. Structural edits and viewport changes
retain full affected-row rendering. The extra 1896 bytes belong to the editor
overlay's BSS; the three-bank/two-object allocation is unchanged.

In the 16-character, 10 MHz guest workload, cycles fall from 306,932,000 to
7,282,000 on 6502 and 402,648,000 to 6,847,000 on Z80. Serial bytes fall from
32,895 to 679 on either CPU. These are simulated measurements; physical typing
confirmation remains pending. See [VI.md](VI.md) for the bounds and retest.

Both-CPU guest checks pass the bounded typing workload, VERA cell contents,
line splitting/merging and horizontal scroll/reset, plus the existing normal
edit/save/run, missing-writer, corrupt-overlay and catalog-exhaustion scenarios.
Both memory gates pass. Matching VI.COM and VI.OVL are staged in both SD trees;
replace both files together. The writer, BASIC and firmware are unchanged by
this responsiveness revision.

## Accepted VI handoff and next BASIC work

The user reports the typing revision is much better after accepting the initial
edit/save/run steps. Initial VI is complete for the agreed scope; undo, search,
save-as and other extensions remain optional follow-ups. The user's physical
CPU was not specified, so this does not claim a separate full hardware matrix.
Both-CPU guest, rendering/performance and memory results above remain valid.

BASIC's current shared input/frame/bitmap/PSG bindings and the standalone
VI/save/shell/BASIC workflow are delivered. The larger general-purpose BASIC
plan is not complete: richer IF/THEN/ELSE, real arithmetic/math, further array
and file-language features, graphical text/sprites and higher-level audio remain
separate slices. Recommended next bounded task: richer IF/THEN/ELSE, with
documented nesting/colon behavior and identical fixtures on both CPUs, followed
by defining the initial language profile and prioritizing its remaining gaps.
