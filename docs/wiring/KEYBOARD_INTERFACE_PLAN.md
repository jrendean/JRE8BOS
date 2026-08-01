# Keyboard Interface Plan

Date: 2026-08-01
Project: JRE8BOS
Status: direct PS/2 polling retired; uniform keyboard interface TBD

## Decision

The experimental direct PS/2 keyboard path has been removed from the build. The
Z80 8255 wiring proved that the keyboard signals were electrically alive, but
foreground polling missed too many frames to be a good resident console-input
foundation.

Future keyboard work should use a uniform hardware boundary shared by 6502, Z80,
and later systems. The OS should see a simple "key byte available / read key
byte" transport, with scan-code translation and shell editing above that
transport.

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
  - Presents a simple parallel, SPI-like, or UART-like interface to any CPU.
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
- Feed UART and keyboard input into a shared console input queue only after the
  keyboard transport is reliable.
- Do not add resident PS/2 polling back to `SYSTEM.BIN` unless it is only a
  temporary diagnostic build option.
