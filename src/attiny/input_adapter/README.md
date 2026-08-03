# JRE8BOS ATtiny Input Adapter

This folder is for firmware that runs on a small AVR input adapter, separate
from the 6502/Z80 OS builds.

First hardware target:

- ATtiny261A
- one PS/2 keyboard
- two SNES controller ports
- latch/clock/data host interface

The firmware has its own top-level make targets, but it remains a separate
artifact similar in spirit to the GAL sources. It is not part of the normal 6502
or Z80 OS builds.

Build target:

```text
make attiny_input_adapter
```

Expected artifacts:

- `output/attiny/input_adapter_attiny261.elf`
- `output/attiny/input_adapter_attiny261.hex`

Program target:

```text
make attiny_input_adapter_program
```

The program target defaults to `ATTINY_AVRDUDE_PROGRAMMER=usbasp`. Override that
make variable for a different programmer.

For TL866/XGecu programming, build the hex with `make attiny_input_adapter` and
load `output/attiny/input_adapter_attiny261.hex` manually in the programmer
software. Leave fuses at factory defaults for the first smoke test.

Prototype signal map used by `input_adapter_attiny261.c`:

- Host PB0: latch input
- Host PB1: clock input
- Host PB2: data output
- Host PB3: ready output
- PS/2 PB4: keyboard clock input
- PS/2 PB5: keyboard data input
- SNES PA0: shared latch output
- SNES PA1: shared clock output
- SNES PA2: controller 1 data input
- SNES PA3: controller 2 data input

On ATtiny261A/461A/861A PDIP-20, PB0/PB1/PB2 are physical pins 1/2/3 and also
the ISP MOSI/MISO/SCK pins. PB7 is physical pin 10 and reset. Disconnect or
isolate the host interface while programming if the adapter is wired in-system.

The first firmware pass samples PS/2 clock on PB4/PCINT12, queues raw PS/2
set-2 key up/down scan-code events, and queues SNES state-change messages.
It clears `CLKPR` at startup so a factory CKDIV8 part runs at the full internal
oscillator rate. The keyboard path accepts set-2 `F0 xx` breaks and set-1
high-bit breaks, reports status bytes such as `$AA`, and emits first-pass
ASCII/control character messages for common set-2 keys. Host command writes,
mouse support, and four-controller support are later steps.

The ATtiny261A build is very close to the 2 KB flash limit. The make target
creates `input_adapter_attiny261.bin` and fails if the flash image exceeds
`ATTINY_FLASH_MAX`.

See:

- `docs/AVR_TOOLCHAIN_WINDOWS.md`
- `docs/wiring/ATTINY_INPUT_ADAPTER_PLAN.md`
- `docs/wiring/KEYBOARD_INTERFACE_PLAN.md`
