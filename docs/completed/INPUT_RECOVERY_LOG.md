# Accepted input recovery investigation log

Archived 2026-11-29 after BASIC/input recovery was accepted on both physical
CPUs. This preserves intermediate hypotheses, failed builds, historical hashes
and then-pending test requests. Those requests are superseded by the accepted
result at the end; do not deploy an old diagnostic image from this record.
BASIC's general slowness and ongoing performance/memory work remain active in
[NEXT_WORK.md](../NEXT_WORK.md). Current firmware instructions remain in
[the input adapter README](../../src/firmware/Input/README.md).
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
and BASIC/DEMOS/CONTROLS.BAS from the corresponding output/sd tree, then reboot.
Run BASIC BASIC\DEMOS\CONTROLS.BAS. Move slowly in one direction, press Space and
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

