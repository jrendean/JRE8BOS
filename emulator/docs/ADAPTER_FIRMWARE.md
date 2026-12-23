# ATtiny861A firmware fixture

`tests/adapter/run.sh` executes the actual ATtiny861A flash image through
simavr. The fixture supplies the 8 KiB flash and 512-byte SRAM geometry, ports
A and B, and the shared pin change interrupt used by the firmware. It drives
PS/2 frames and reads the firmware's READY, LATCH, CLOCK and DATA protocol.
A controller shifts active-low button bits in response to firmware output
edges. The test checks make/break, character translation, parity error and
recovery, and controller press/release packets. It also clocks host-to-mouse
commands, checks parity and stop bits, acknowledges each command, and tests
three-byte and negotiated four-byte movement/button/wheel packets.

Build `make attiny_input_adapter` with the repository AVR toolchain. From the
repository root on Linux or WSL, run this against a checkout or source archive
of the pinned simulator:

```sh
bash emulator/tests/adapter/run.sh /path/to/simavr output/attiny/input_adapter_attiny861a.bin
```

The test builds under `output/experiments/emulator-adapter`. It requires a
Linux C compiler and linker. The normal build and Windows package have no
simavr dependency. The existing packet model remains the runtime adapter.

[simavr](https://github.com/buserror/simavr/tree/56ceb63de7a9529f24eddd3f5114c6a38fb3a1ae)
by Michel Pollet and contributors is an external test dependency at
`56ceb63de7a9529f24eddd3f5114c6a38fb3a1ae`. The source checkout retains its
GPL license and file notices. The fixture compiles upstream simulator sources
as supplied, excludes the CLI and ELF/DWARF loader, and adds the local GPIO
and interrupt fixture in `tests/adapter/test_firmware.c`. No simulator source
or binaries are bundled. The register map follows the
[Atmel ATtiny261A/461A/861A datasheet](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/doc8197.pdf),
8197C-AVR-05/11, sections 9, 10 and 21.

Validation covered wheel-enabled image SHA-256
`eb3cbda689bc9e0865b5052d320f864cd0e8f5bfef856286b358d97501ac9af2` and
standard image `2f5f4d29b7fe7c1c32893368444643e0444b3e1969f0d659a0e4837e0cbd04ca`.
Evidence is in `output/logs/emulator-finish/adapter-mouse-*.log`.
This nominal digital fixture uses an 8 MHz core and settled GPIO levels.
Additional PS/2 failure cases, complete MCU peripherals, measured pin timing
and integration into the guest scheduler remain open.

## Native ATtiny execution core

`src/cpu/avr.c` independently implements the ATtiny861A instruction/register
subset used by the supplied adapter firmware, including SRAM/stack, SREG,
GPIO and shared pin-change interrupts. It uses Microchip's AVRe instruction
cycle counts. Unsupported opcodes, peripherals, clock prescalers and invalid
data addresses return explicit errors. This is the existing input peripheral,
not another supported host CPU board.

The normal build supplies `jre8emu_adapter_tests FIRMWARE_BIN`. It runs the
same maintained pin sequences and expected packets as the simavr fixture;
no firmware or simulator is bundled. Both recorded standard and wheel images
pass keyboard/parity/recovery, mouse negotiation/motion, SNES and host transfer.
CTest independently checks 1,572,864 arithmetic/flag cases plus skip/call/stack,
interrupt delay, pin toggling and fault boundaries. Instruction commits are
coarse boundaries; this is not an electrical or complete MCU model. Timers,
ADC, EEPROM, programming and unrelated instructions are outside this core.
Runtime scheduling/host-input integration is the next batch.

Behavioral reference: Microchip Technology [AVR Instruction Set Manual,
DS40002198B, 2021](https://ww1.microchip.com/downloads/en/DeviceDoc/AVR-InstructionSet-Manual-DS40002198.pdf).
The independently written executor imports no simulator code or publication
text. Register/pin geometry uses the previously recorded Atmel 8197C datasheet.

## Runtime firmware backend

Choose **ATtiny firmware** in desktop Settings, or supply
`--adapter-firmware output/attiny/input_adapter_attiny861a.bin` to the CLI.
An empty setting retains packet input. The per-CPU INI key is
`AdapterFirmware`. Build the raw image with `make attiny_input_adapter`; the
package does not bundle firmware. Both standard and wheel images above work.
The selected image is validated before replacing a running session.

The AVR advances at a nominal 8 MHz alongside either host CPU. PPI LATCH/CLOCK
lines drive PB0/PB1; READY/DATA are read from the firmware's PB3/PB2. Keyboard
make/break/modifiers go over PS/2 pins, mouse commands are acknowledged with
standard/wheel negotiation and framed reports, and all four SNES states are
shifted on the firmware's latch/clock edges. No prepared adapter packets are
written into MCU RAM. Separate PS/2 links can finish in either order.

Wire queues apply backpressure to the bounded host queue. Focus release sends
breaks for keys already handed to the firmware, including consumed modifiers.
Host-queue overflow releases known transmitted keys after the backlog; later
makes/typematic events recover holds. CPU reset retains the separately running
ATtiny and pending releases. The PS/2 device tier supplies nominal digital
edges, not measured keyboard/mouse latency, analog lines or arbitrary devices.

Format-5 snapshots retain flash/SRAM/registers, the AVR clock boundary,
interrupt delay, PS/2 transfers/queues/negotiation, SNES latches and host mode.
Load requires the same external firmware flash identity. Formats 1-4 remain
loadable and restore their packet backend. Run manifests name the backend and
hash the complete 8192-byte flash (unused bytes padded with FF).

Validation: `jre8emu_adapter_runtime_tests` is an offline scheduling/snapshot
CTest. Passing a firmware filename additionally tests real startup, keyboard,
modifiers/release, mouse/wheel, SNES and both host-CPU snapshots during startup.
`smoke_desktop.ps1 -Machine all -AdapterFirmware FILE` boots both real guests
and runs UART DIR plus firmware-keyboard DIR, including reset and CPU switching.
MSVC passes 20 CTests; Linux GCC/Clang pass 22. Evidence is under
`output/logs/emulator-finish/adapter-runtime-*`. No SD update is required.
