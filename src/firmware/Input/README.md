# JRE8BOS ATtiny Input Adapter

This folder is for firmware that runs on a small AVR input adapter, separate
from the 6502/Z80 OS builds.

2026-12-05 combined follow-up: [keyboard/mouse held-state and adapter recovery](../../../docs/completed/audit/ATTINY_INPUT_RECOVERY.md)
is automatically validated in both profiles and hardware-accepted on both 6502
and Z80 systems by user report, 2026-12-05. The
single main wheel HEX is 5394 flash bytes, 4 initialized RAM bytes and 222 BSS
bytes. It includes the accepted SNES fix plus modifier, scan-code, device-reset
and host-abort corrections. Use its final image/hash and three scoped checks;
no ROM or SD update is involved. The protocol references in that report cover
the independently written Set-2 handling.

2026-12-05 follow-up: [SNES FIFO retry and loss-marker recovery](../../../docs/completed/audit/ATTINY_SNES_RECOVERY.md)
is implemented and automatically validated in both profiles. The user reports the SNES hardware check passed on 2026-12-05; adapter/board count was not specified. The accepted SNES baseline used 4812 flash bytes and 154 BSS bytes.
That accepted baseline changes only ATtiny firmware; its focused hardware check does not require
replacing ROM, SYSTEM or SD files. The accepted baseline below remains historical.

Current acceptance, 2026-11-29: BASIC/input recovery works on both physical
systems with the main receive-integrity build (4770 flash bytes, BSS 153).
Normal BASIC builds omit optional diagnostic logging. Historical promotion and
failed diagnostic-build records do not identify the current HEX byte-for-byte.
In-system programming requirements are [documented for later](../../../docs/hardware/IN_SYSTEM_PROGRAMMING.md);
the accepted pin map is unchanged.

Current hardware target:

- ATtiny861A
- one PS/2 keyboard port
- one PS/2 mouse port
- four SNES controller ports
- latch/clock/data host interface

The firmware has its own top-level make targets, but it remains a separate
artifact similar in spirit to the GAL sources. Normal 6502 and Z80 OS builds
include the host-side ATtiny input path. If the adapter is absent and the host
READY line floats/asserts, resident polling backs off after repeated idle or
invalid messages so serial console input remains usable.

Build target:

```text
make attiny_input_adapter
```

Expected artifacts:

- `output/attiny/input_adapter_attiny861a.elf`
- `output/attiny/input_adapter_attiny861a.hex`

Program target:

```text
make attiny_input_adapter_program
```

The program target defaults to `ATTINY_AVRDUDE_PROGRAMMER=usbasp`. Override that
make variable for a different programmer.

For TL866/XGecu programming, build the hex with `make attiny_input_adapter` and
load `output/attiny/input_adapter_attiny861a.hex` manually in the programmer
software. Leave fuses at factory defaults for the first smoke test.

Prototype signal map used by `input_adapter_attiny861.c`:

- Host PB0: latch input
- Host PB1: clock input
- Host PB2: data output
- Host PB3: ready output
- PS/2 keyboard PB4: clock input
- PS/2 keyboard PB5: data input
- SNES PA0: shared latch output
- SNES PA1: shared clock output
- SNES PA2: controller 1 data input
- SNES PA3: controller 2 data input
- SNES PA4: controller 3 data input
- SNES PA5: controller 4 data input
- PS/2 mouse PA6: clock input
- PS/2 mouse PA7: data input

On ATtiny261A/461A/861A PDIP-20, PB0/PB1/PB2 are physical pins 1/2/3 and also
the ISP MOSI/MISO/SCK pins. PB7 is physical pin 10 and reset. Disconnect or
isolate the host interface while programming if the adapter is wired in-system.

The firmware samples keyboard PS/2 clock on PB4/PCINT12 and mouse PS/2 clock on
PA6/PCINT6. It initializes both devices, decodes set-2 keyboard scan codes, and
uses corrected transmission and wheel negotiation by default after physical
acceptance on 2026-11-28. `make attiny_input_adapter` produces the main
`output/attiny/input_adapter_attiny861a.hex`, replacing temporary diagnostic
HEX variants. It negotiates wheel mode with sample rates 200/100/80 then Get ID.
Use `ATTINY_MOUSE_WHEEL=0` for a standard-only build.
ID 0 retains three-byte standard packets; IDs 3/4 use four bytes. Commands
validate ACK, with bounded waits and at most three attempts on RESEND. Missing
ACK/ID or an unknown ID disables optional wheel decoding rather than guessing
packet boundaries. Default standard decoding now accepts complete three-byte
packets even after unconfirmed startup ACK. Keyboard/SNES/host service still
runs. It clears `CLKPR` so a
factory CKDIV8 part runs at the full internal oscillator rate. SNES controller
state changes are reported for all four PA2..PA5 data inputs. Host latch and
clock history is sampled from the physical pins during startup, and incomplete
host reads are abandoned on latch release or timeout so they cannot suppress
SNES polling.

US PS/2 set-2 keyboard translation lives in `ps2_keymap_us.c`. The adapter keeps
only one layout, but the keymap is separate from the timing/protocol code and
covers printable main-keyboard keys, keypad printable keys, common control
characters, Shift, Ctrl, and Caps Lock.

The default make target now builds for ATtiny861A and fails if the flash image
exceeds `ATTINY_FLASH_MAX`.

Wheel events use type `0x32`, device 5, signed delta in the low byte, high byte
zero. Sign follows the PS/2 packet (normally positive toward the user/down).
ID 3 uses a signed byte; basic ID 4 uses a signed nibble and extra buttons in
button bits 3/4. Explorer horizontal/6-bit extensions are outside this profile.
The four-byte host format is unchanged. Relative events may be lost on queue
overflow; a failed button enqueue is retried on the next packet. Hotplug remains
follow-on work. Physical timing/compatibility is not established by host tests.

Printable keys/arrows now emit raw down/up as well as character/navigation
events for held-key controls. Event or PS/2 RX overflow queues status `0x7F`,
device 0, low `0x01`, high 0 once space is available. Apps reset retained
controls; lost characters/motion cannot be recovered.

Protocol reference: [Linux PS/2 mouse driver](https://github.com/torvalds/linux/blob/master/drivers/input/mouse/psmouse-base.c)
for negotiation and ID-specific wheel formats. No Linux source is linked.

`make test_input` checks negotiation, standard fallback, signed wheel decoding,
status-like payload bytes, overflow and queue-full behavior. `make test_control`
checks resident event acceptance. `UTILS/INPUT mouse` prints `mouse wheel ... dz
+/-xx`. Emulator wheel injection remains paused with other device feature work.

Physical acceptance: flash the default firmware, then fully power off/on the
mouse and adapter (CPU reset alone does not reset the mouse's packet mode).
Verify movement/buttons through `UTILS/INPUT watch` or `UTILS/INPUT mouse` on
both CPUs. Wheel events require a wheel-capable negotiated ID; verify direction
only after ordinary input works. Check keyboard/SNES and shell typing on
both CPUs. No flashing is
performed by the build or test targets.

## Mouse failure diagnostics

The initial standard-profile candidate did not restore physical input. After
independent standard receive decoding was added, the user reports ordinary
movement/buttons working. The subsequent corrected wheel profile was accepted
on both Z80 and 6502 after flashing the main HEX. Standard-only builds omit
wheel negotiation by design; the default main build includes it.
The main `output/attiny/input_adapter_attiny861a.hex` now contains the accepted
wheel profile and these PS/2-keyboard diagnostic bindings. Standard-only builds
still support independent standard receive decoding:

1. Cold power cycle adapter/mouse, then run `UTILS/INPUT WATCH 200`.
2. Press F12 on the attached PS/2 keyboard (not a serial-terminal function key).
3. Move/click the mouse, stop moving, then press F12 again.
4. If no movement events appear, press F11 once to retry startup, then repeat
   movement/clicks and F12. F11 waits for the event queue and active host read
   to drain before its bounded command transaction. It does not reset the AVR.
5. Preserve the `INPUT status dev $05` lines from each report. Ctrl-C exits.

The existing INPUT binary prints `val $VVTT`: low byte TT is the diagnostic tag,
high byte VV is its value. No new resident or INPUT binary is needed for these
status messages. F12 requests a fresh report; startup-only messages may already
have been discarded by normal console input before WATCH launches.

| Tag | Value |
| --- | --- |
| D0 | Flags: bit 0 = F4 ACK confirmed; bit 1 = wheel build; bits 2/3 = live mouse clock/data high; bit 4 = mouse pin-change mask/group enabled |
| D1 | Last startup command (normally F4) |
| D2 | Last received command response, zero if none |
| D3 | Last TX failure stage: 0 success, 1 idle, 2 initial clock, 3 data, 4 parity, 5 stop, 6 ACK clock, 7 ACK data, 8 missing response byte, 9 unexpected reply, 10 RESEND exhausted |
| D4/D5 | Low/high bytes of assembled mouse RX count (includes command responses) |
| D6/D7 | Low/high bytes of receive-path clock-falling count; excludes host TX with interrupts masked |
| D8 | Last assembled mouse RX byte |
| D9 | Negotiated mouse ID: 0 standard, 3 wheel, 4 basic Explorer |

Counts wrap at 65536. They distinguish no receive edges, edges without assembled
bytes, and bytes without decoded events; they are not oscilloscope captures.
Existing tests now feed complete PS/2 bit frames through production sampling,
RX queue and decoding with the startup-ACK flag clear, check F12's report and
verify F11 defers during an active read/nonempty queue. Physical ACK/clock timing
still needs board evidence beyond the functional acceptance recorded below.

## TX timing correction after the physical F12 report

The user's standard-profile report was D0=1C, D1=F4, D2=00, D3=08,
D4=35, D5=01, D6=5B, D7=0D, D8=00. It shows no confirmed F4 response byte;
the receiver assembled 309 bytes and observed 3419 receive falling edges since
startup. Those counters may include later movement and do not prove a command
reply was received. D0's line flags are a live snapshot, not a continuity test.

The transmitter had advanced through an extra clock before putting bit zero
on the bus, and updated data after rising edges. It now sets each command bit
and odd parity during clock-low, releases stop during clock-low, and samples
the electrical ACK at its low phase. Reception is re-enabled there so ACK-rise
updates edge history and an immediate FA start is not cleared or consumed.
It also restores the caller's interrupt mask instead of enabling extra sources.

Protocol evidence: [Cypress PS/2 timing, page 3](https://www.infineon.com/assets/row/public/documents/30/396/infineon-ps2d-001-13681-software-module-datasheets-en.pdf)
and [Microchip TB055, page 2](https://ww1.microchip.com/downloads/en/appnotes/91055c.pdf).
No external firmware source is copied into this project.

`make test_input` now tests both firmware profiles and drives the actual TX
routine against a device-side pin sequence for both ports, checking sampled
command bits, parity, stop, ACK/NACK, timeouts and immediate FA reception. A
saved pre-fix transmitter fails the same rising-edge data assertion. These
checks establish a code correction, not physical timing acceptance.

2026-11-28 promotion (historical): `output/attiny/input_adapter_attiny861a.hex`, the accepted wheel
txfix profile promoted to the main build. Superseded diagnostic HEX copies are
removed after confirming the main file is byte-identical to the accepted image.
Use `ATTINY_MOUSE_WHEEL=0` to build a standard-only alternative if needed.

To verify a board: flash the main image, cold power cycle, run
`UTILS/INPUT WATCH 200`, then tap PS/2 F12. Successful negotiation should show
D0 confirmation bit set, D2=FA, D3=00 and D9=03 or 04. D9=00 means the device
remained standard, so no wheel event is expected. Move/click/scroll and preserve
the report if initialization or wheel events still fail. F11 retries and emits
a new report if needed.

Physical acceptance reported 2026-11-28: the wheel txfix image produces D0=1F,
D1=F4, D2=FA, D3=00, D9=03, wheel +01/-01, movement and right/left/middle
press/release events. Initial RX count 000A and edge count 006E, then 00B2/07A6,
are consistent with complete eleven-bit receive frames. The user subsequently
flashed the main HEX and explicitly confirmed mouse operation on both Z80 and
6502. Mouse movement, buttons and wheel work is complete for both current boards.
This accepts functional negotiation/scrolling, not exhaustive electrical timing,
all mice or hotplug recovery. Standard builds remain available without scrolling.

See:

- `docs/toolchains/AVR_TOOLCHAIN_WINDOWS.md`
- `docs/completed/ATTINY_INPUT_ADAPTER_PLAN.md`
- `docs/completed/KEYBOARD_INTERFACE_PLAN.md`

### Host-edge servicing and motion retention (accepted)

The current firmware handles host LATCH/CLOCK through pin-change interrupts,
with foreground packet preparation and bounded ISR serialization. Transactions
remain active through their final bit until LATCH falls. Signed relative X/Y/
wheel totals survive a busy host outside the event FIFO; keyboard/button/status
messages retain FIFO priority and motion/wheel service alternates. Genuine
FIFO/RX loss or accumulator saturation still reports INPUT_LOST.

Both standard/wheel profiles test host serialization, timeout/restart, parity,
PS/2 command handoff, delayed exact motion totals and real overflow. Physical
BASIC/input recovery is accepted on Z80 and 6502. The old intermediate flash/
SD replacement instructions are superseded; historical evidence is retained in
[the accepted recovery log](../../../docs/completed/INPUT_RECOVERY_LOG.md).
### PS/2 receive integrity follow-up (hardware accepted)

This follow-up fixed false wheel events during movement-only testing in raw
INPUT and BASIC. Held mouse buttons also register. The revision prepares host
packets in the foreground; the host ISR only serializes a prepared packet.
FIFO/motion processing no longer extends host interrupt latency. PS/2 reception
uses constant-time shifts and validates odd parity and stop bits. Damaged mouse
streams discard partial packets and retry initialization before decoding resumes.

Receive errors emit STATUS E1 with flags 01=parity, 02=stop, 04=timeout,
08=receive FIFO full, followed by the existing INPUT_LOST marker. The diagnostic
BASIC frontend prints mouse/keyboard RX error labels and the flags. Standard
consumers retain loss reporting without needing an OS update.

Both firmware profiles pass interleaved host/PS2 receive tests, rejection and
recovery tests, real-wheel preservation and the existing motion-retention tests.
Current image uses 4770 flash bytes and 153 BSS bytes. For this revision, flash
the main HEX and replace only OS/BASIC.COM from output/sd/z80 for diagnostic
labels; retain the already installed SYSTEM.BIN and BASICDEV.OVL. Power-cycle
the mouse, adapter and computer. Move without scrolling: wheel totals must stay
zero while movement samples advance. Then test scrolling separately. These tests
passed physical confirmation on Z80 and 6502, reported by the user 2026-11-29.
No clock-delay or fuse change is needed.
