# Keyboard Interface Plan

Date: 2026-08-01
Project: JRE8BOS
Status: complete for the current Z80/6502 adapter-input milestone; direct PS/2
polling retired and keyboard/mouse/wheel plus resident input APIs accepted.

## Decision

The experimental direct PS/2 keyboard path has been removed from the build. The
Z80 8255 wiring proved that the keyboard signals were electrically alive, but
foreground polling missed too many frames to be a good resident console-input
foundation.

Future keyboard work should use a uniform hardware boundary shared by 6502, Z80,
and later systems. The OS should see a simple "key byte available / read key
byte" transport, with scan-code translation and shell editing above that
transport.

The implemented direction is a small ATtiny-based input adapter. It owns PS/2
timing and controller polling, then presents a CPU-paced
latch/clock/data interface to JRE8BOS. This avoids requiring I2C support on each
CPU board and keeps timing-sensitive code out of `SYSTEM.BIN`.

The firmware is in `src/firmware/Input/`. The ATtiny861A adapter builds
separate PS/2 keyboard and mouse support plus four SNES controller ports. `UTILS\INPUT` is now
the host-side diagnostic for keyboard, character, mouse, and SNES controller
adapter messages.

The ATtiny build target is `make attiny_input_adapter`; it produces
`output/attiny/input_adapter_attiny861a.hex` when an AVR toolchain is installed.
The first host-side diagnostic is `UTILS\INPUT`; use `utils\input lines`,
`utils\input`, and `utils\input watch [count]` to inspect queued adapter messages. Use `utils\input chars
[count]` to view only translated character/control messages.

Validated Z80 examples include:

```text
INPUT status dev $00 val $00AA
INPUT char dev $00 val $000D <CR>
INPUT char dev $00 val $004C 'L'
INPUT char dev $00 val $006C 'l'
INPUT char dev $00 val $0020 ' '
```

## Lessons From The Retired Experiment

- PS/2 clock/data are open-collector style and need pull-ups.
- Direct Z80 8255 mode-0 polling can see valid set-2 scan codes, but it does not
  latch clock edges or buffer bytes.
- A Z80 PIO or 6522 VIA can work better when an interrupt-capable pin catches the
  PS/2 clock edge.
- A portable OS should not depend on CPU clock speed or exact polling-loop timing
  for console input.

## Candidate Hardware Directions

- Small microcontroller keyboard adapter:
  - Reads PS/2 or USB HID.
  - Buffers scan codes or translated key events.
  - Presents a simple latch/clock/data interface to any CPU.
  - Best fit for portability and iteration.
- 8042-style keyboard controller:
  - Historically appropriate and already keyboard-focused.
  - Worth considering if the part, bus timing, and command behavior are well
    documented.
- AMI `MEGA-KB-H-WP` or similar keyboard-controller parts:
  - Worth investigating as controller-class devices.
  - Do not design around them until pinout, host protocol, and initialization
    behavior are confirmed.
- CPU-local interrupt solution:
  - Z80 PIO or 6502 VIA interrupt handling can be reliable per platform.
  - Useful for period-correct builds, but it is not a uniform solution by itself.
- Pure shift-register logic:
  - Can be educational, but usually needs additional latch/status/control logic
    to become a clean CPU-readable keyboard device.

## References To Revisit

- `https://6502.org/forum/viewtopic.php?t=7833`
- `https://github.com/X16Community/x16-smc/tree/main`
- `https://sites.google.com/view/erics-projects/z-80-projects-page/z-80-pio-ps2-keyboard-interface`

## Future Software Shape

- Keep the hardware transport platform-specific.
- Keep key-event buffering and scan-code translation portable.
- First resident integration exists: `SYSTEM.BIN` initializes the adapter host
  pins and `console_getline()` polls both UART input and translated adapter
  keyboard characters. Raw key/status/SNES messages are ignored by the shell.
  Adapter character messages are drained into a small resident character queue
  so raw down/up messages do not make normal typing overflow the adapter queue.
- The shared console input queue now supports backspace, left/right cursor
  editing, and four session-only history entries through up/down. UART CSI arrow
  sequences and adapter navigation messages use the same internal events. There
  is intentionally no SD-backed history, Home/End, or Delete support yet.
- Do not add resident PS/2 polling back to `SYSTEM.BIN` unless it is only a
  temporary diagnostic build option.

## ATtiny Input Adapter Prototype

Current target:

- ATtiny861A.
- One PS/2 keyboard port.
- One PS/2 mouse port.
- Four SNES controller ports.
- Host interface compatible with simple 6502 VIA and Z80 8255 GPIO.

Completed acceptance:

- Completed: wheel-mouse packets, movement and buttons are hardware-accepted
  on both Z80 and 6502 after flashing the main HEX. See `docs/WORK_STATUS.md`.
- Completed: resident non-console adapter events use `input_poll`.

### Host Interface

The host interface is intentionally SNES-like and CPU-paced:

- `ADAPT_LATCH`: CPU -> adapter
- `ADAPT_CLOCK`: CPU -> adapter
- `ADAPT_DATA`: adapter -> CPU
- `ADAPT_READY`: adapter -> CPU, optional but strongly preferred for resident
  keyboard input
- `+5V`
- `GND`

The host asserts latch to select or snapshot the next message, then clocks bits
out at whatever speed is comfortable for that CPU board. This is appropriate for
C implementations on both current systems because the adapter is not timing the
host.

### Adapter-Side Inputs

PS/2 keyboard:

- `PS2_CLK`
- `PS2_DATA`
- pull-ups on both lines

PS/2 mouse:

- `PS2_MOUSE_CLK`
- `PS2_MOUSE_DATA`
- pull-ups on both lines

SNES controllers:

- shared `SNES_LATCH`
- shared `SNES_CLOCK`
- `SNES_DATA1`
- `SNES_DATA2`
- `SNES_DATA3`
- `SNES_DATA4`

### Message Format

The first host-facing message format should be fixed-length and small. A 32-bit
message is enough for the first prototype:

- byte 0: message type and flags
- byte 1: device id
- byte 2: value low
- byte 3: value high

Initial message types:

- `0x00`: no event / no data
- `0x10`: keyboard key down
- `0x11`: keyboard key up
- `0x12`: keyboard translated character
- `0x13`: keyboard navigation, value low = left/right/up/down
- `0x20`: SNES controller state changed
- `0x30`: PS/2 mouse moved
- `0x31`: PS/2 mouse buttons changed
- `0x7F`: adapter status/debug

The adapter should maintain an internal event queue. Keyboard input cannot become
the main system input unless the adapter buffers events while the OS is busy.

### Why Not I2C First

I2C could work, and AVR USI can implement it, but it pushes an I2C master onto
each CPU platform. That would likely require Z80- and 6502-specific timing work
or assembly. The latch/clock/data protocol matches the simple synchronous
controller wiring already proven during SNES bring-up, avoids bus
arbitration/ack timing, and keeps the CPU side simple.
