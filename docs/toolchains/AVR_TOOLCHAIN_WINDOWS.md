# AVR Toolchain On Windows

Date: 2026-08-01
Project: JRE8BOS
Status: setup notes for ATtiny input-adapter firmware

These notes track the Windows AVR setup used for the ATtiny input-adapter
prototype under `src/firmware/Input/`.

The repository-wide setup now keeps the portable toolchain under
`C:\JRE8BOS-Tools\avr8-gnu-toolchain` and AVRDUDE under
`C:\JRE8BOS-Tools\avrdude`. See [../GETTING_STARTED.md](../../GETTING_STARTED.md)
and dot-source `scripts\utils\activate_toolchain.ps1` from the repository root.

Primary setup reference:

- `https://www.tonymitchell.ca/posts/setup-avr-toolchain-on-windows/`

The guide covers installing:

- Microchip AVR 8-bit GNU toolchain, which provides `avr-gcc` and
  `avr-objcopy`
- AVRDUDE, which programs the chip
- optional GnuWin32 tools, including `make`
- a command-prompt helper that adds the AVR tools to `PATH`

This repo already uses GNU Make for the main 6502/Z80 builds, so GnuWin32 is
only needed if the current shell cannot already run `make`.

## Expected Tools

After setup, a new shell should be able to find these commands:

```powershell
avr-gcc --version
avr-objcopy --version
avrdude
make --version
```

If `avr-gcc`, `avr-objcopy`, or `avrdude` are not found, update the shell PATH
or run the AVR setup command script from the guide before building firmware.

Verified local toolchain:

- `avr-gcc.exe (AVR_8_bit_GNU_Toolchain_4.0.0_52) 15.1.0`
- `avr-objcopy` from `AVR_8_bit_GNU_Toolchain_4.0.0_52`

## JRE8BOS ATtiny Build

Build the ATtiny861A input adapter firmware:

```powershell
make attiny_input_adapter
```

Expected output:

```text
output/attiny/input_adapter_attiny861a.elf
output/attiny/input_adapter_attiny861a.hex
output/attiny/input_adapter_attiny861a.bin
```

The `.hex` file is the flash image to program into the ATtiny861A.
The `.bin` file is used by the makefile size guard; `ATTINY_FLASH_MAX` defaults
to 8192 bytes for ATtiny861A.

## Programming

Default programming target:

```powershell
make attiny_input_adapter_program
```

The makefile defaults are:

```text
ATTINY_MCU=attiny861a
ATTINY_AVRDUDE_PART=t861
ATTINY_AVRDUDE_PROGRAMMER=usbasp
```

Override the programmer if needed:

```powershell
make attiny_input_adapter_program ATTINY_AVRDUDE_PROGRAMMER=<programmer>
```

If the programmer needs an explicit port, invoke `avrdude` directly or extend
the make target with an `ATTINY_AVRDUDE_PORT` variable.

For the first prototype, out-of-circuit programming with a TL866/XGecu
programmer is a good path:

1. Run `make attiny_input_adapter`.
2. Open `output/attiny/input_adapter_attiny861a.hex` in the TL866/XGPro software.
3. Select the exact ATtiny861A package/device.
4. Program flash.
5. Leave fuses at factory/default settings for the first smoke test unless a
   later firmware change explicitly requires a different clock or brown-out
   setting.

When using the TL866 flow, do not run `make attiny_input_adapter_program`; that
target is only for AVRDUDE-supported ISP programmers.

## In-System Programming Note

The current prototype pin map uses ATtiny PB0, PB1, and PB2 for the host
latch/clock/data interface. These are also AVR ISP pins:

- PB0: MOSI
- PB1: MISO
- PB2: SCK
- PB7: RESET

Disconnect or isolate the JRE8BOS host interface while programming the ATtiny,
or use jumpers/series resistance so the host and programmer do not drive the
same lines against each other.

## First Bring-Up Checklist

1. Open a shell with AVR tools on `PATH`.
2. Verify `avr-gcc`, `avr-objcopy`, and `avrdude` are visible.
3. Run `make attiny_input_adapter`.
4. Program `output/attiny/input_adapter_attiny861a.hex`.
5. Wire only power, ground, ISP, and the minimum host lines for the first smoke
   test.
6. Add PS/2 keyboard/mouse and SNES controller wiring after the adapter can be
   flashed repeatedly without disconnecting half the board.
