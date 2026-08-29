# JRE8BOS ATtiny Input Adapter

This folder is for firmware that runs on a small AVR input adapter, separate
from the 6502/Z80 OS builds.

Current hardware target:

- ATtiny861A
- one PS/2 keyboard port
- one PS/2 mouse port
- four SNES controller ports
- latch/clock/data host interface

The firmware has its own top-level make targets, but it remains a separate
artifact similar in spirit to the GAL sources. It is not part of the normal 6502
or Z80 OS builds.

The OS images skip host-side ATTiny input polling by default so an unwired
adapter ready line cannot look like pending input and slow down serial console
typing. Build the OS with `INPUT_ADAPTER=1` once the ATTiny adapter is wired.
Longer term, add a firmware ID/status handshake or a defined hardware pull-down
so the OS can detect the adapter at runtime.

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
decodes standard 3-byte PS/2 mouse packets. It clears `CLKPR` at startup so a
factory CKDIV8 part runs at the full internal oscillator rate. SNES controller
state changes are reported for all four PA2..PA5 data inputs.

US PS/2 set-2 keyboard translation lives in `ps2_keymap_us.c`. The adapter keeps
only one layout, but the keymap is separate from the timing/protocol code and
covers printable main-keyboard keys, keypad printable keys, common control
characters, Shift, Ctrl, and Caps Lock.

The default make target now builds for ATtiny861A and fails if the flash image
exceeds `ATTINY_FLASH_MAX`.

See:

- `docs/AVR_TOOLCHAIN_WINDOWS.md`
- `docs/wiring/ATTINY_INPUT_ADAPTER_PLAN.md`
- `docs/wiring/KEYBOARD_INTERFACE_PLAN.md`
