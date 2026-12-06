# 8088 and 8086 Breadboard Bring-Up

Date: 2026-10-24

Project: JRE8BOS

Status: Breadboard design plan; PLD equations, ROM images, and x86 platform ports still need implementation and hardware validation

## Scope

This document describes self-contained breadboard computers, not the proposed
modular backplane. Each x86 CPU gets its own clock/reset and bus glue while reusing
the JRE8BOS peripheral conventions where practical:

- 16550-compatible UART for the serial console
- 8255 PPI for LCD, ATtiny input-adapter host signals, and optional RTC GPIO
- VERA for video and the active SD-card block-device path
- GAL22V10 for a minimal fixed decoder
- ATF1504AS for an ideal decoder, overlay register, wait-state logic, and
  optional memory-control state
- ATtiny861A input adapter for PS/2 keyboard, PS/2 mouse, and four SNES ports
- MCP1319M 5V reset supervisor with complementary reset outputs and a manual
  reset input

The current `src/firmware/MMU/Common/JRE8MMU.PLD` image is specific to the
16-bit address view of the 6502 and Z80 boards. It cannot be fitted unchanged
to any design in this document. The ATF1504AS device can be reused, but it needs
a new CPU-specific PLD image.

The first milestone for either CPU is deliberately small:

1. Observe valid reset-vector fetches.
2. Execute a ROM loop and prove address/data-bus activity.
3. Test RAM without relying on RAM for the initial stack where possible.
4. initialize the 16550 and print a banner;
5. add the 8255 and ATtiny adapter;
6. add VERA text output;
7. validate VERA SD and only then port the stage-zero and resident loaders.

Do not populate all peripherals before the CPU, ROM, RAM, and UART are stable.

## Shared Electrical Rules

### Power and construction

- Use a regulated 5V supply with enough current for the CPU, programmable
  logic, memories, UART, PPI, and level shifters.
- Put a 0.1uF ceramic capacitor at every IC power pin pair. Add 10uF to 47uF
  bulk capacitance at each breadboard power-entry point.
- Join every breadboard ground rail with short, explicit wires. Do not depend
  on split power rails being internally continuous.
- Keep the oscillator, clock buffer, CPU clock pin, and their ground return
  together. Do not run the clock alongside long data-bus bundles.
- Use 74HCT logic when an original NMOS Intel/AMD CPU drives or receives TTL
  levels. Use a proper dual-supply level translator for a 3.3V VERA module
  unless the exact module explicitly includes 5V-tolerant bus buffering.
- Buffer long or heavily loaded buses in the ideal build. A compact minimal
  breadboard may omit some address buffers, but not required address latches.
- Add 4.7k to 10k pull-ups or pull-downs to asynchronous inputs instead of
  leaving them floating.

### Shared peripheral roles

The intended logical allocation is:

| Function | Device | Register requirement |
|---|---|---:|
| Serial console | 16550 | 8 byte registers |
| LCD and GPIO | 8255 | 4 byte registers |
| Video and SD | VERA | 32 byte registers, offsets `00-1F` |
| Input adapter | ATtiny861A through 8255 | four host signals |
| Optional RTC | MCP7940N through 8255 and 74LS07 | four I2C drive/sense signals |

The active VERA software uses register offsets through `0x1F`, including its
SD data and control registers at `0x1E` and `0x1F`. Connect five register-address
bits. Older notes that describe direct offsets through `0x2E` are stale; the
current driver selects those display registers through VERA's control register.

### 8255 allocation

The following allocation preserves the hardware-tested ATtiny connection and
adds the buffered MCP7940N I2C path:

```text
8255 PB4 -> ATtiny HOST_LATCH
8255 PB5 -> ATtiny HOST_CLOCK
8255 PC0 <- ATtiny HOST_DATA
8255 PC1 <- ATtiny HOST_READY

8255 PB0 -> 74LS07 -> optional MCP7940N SCL
8255 PB1 -> 74LS07 -> optional MCP7940N SDA
8255 PB2 -> spare
8255 PC2 <- optional MCP7940N SDA sense
8255 PC3 <- optional MCP7940N SCL sense

8255 PA0-PA3 and PC5-PC7 -> existing HD44780 LCD interface
```

Connect the ATtiny itself exactly as documented in
`../completed/ATTINY_INPUT_ADAPTER_PLAN.md`. It is not part of the CPU bus and
should meet the CPU only through these PPI signals.

### Reset distribution

Use an MCP1319M selected for a 4.6V threshold and approximately 200ms reset
delay. It provides both reset polarities and a dedicated active-low manual
reset input. The device is SOT-23-5, so use an adapter board for solderless
breadboarding.

```text
MCP1319M SOT-23-5

pin 1  /RST   -> RESET_N, active-low open-drain output with internal pull-up
pin 2  VSS    -> GND
pin 3   RST   -> RESET_H, active-high push-pull output
pin 4  /MR    -> normally-open pushbutton to GND
pin 5  VDD    -> +5V

0.1uF ceramic capacitor directly between pins 5 and 2
```

The `/MR` input has an internal pull-up. Pressing the button asserts both reset
outputs; releasing it starts the selected reset-delay interval. Do not connect
`RESET_N` and `RESET_H` together.

Use the two reset nets as follows:

| Device | Reset connection |
|---|---|
| CP82C84A `/RES` | `RESET_N` |
| 8088/8086 `RESET` | CP82C84A `RESET` (pin 10) |
| GAL or MMU CPLD `RESET_N` | `RESET_N` |
| 8255 `RESET` | `RESET_H` |
| conventional 16550 `MR` | `RESET_H` |
| ATtiny `/RESET` | `RESET_N` only if system-wide reset is desired |

Each x86 board needs one MCP1319M, its SOT-23-5 adapter, a pushbutton, and a 0.1uF supervisor bypass capacitor.

- Adapt VERA reset polarity according to the exact module. Do not assume every
  VERA carrier exposes the same polarity or already contains power-on reset.
- The ATtiny normally performs its own power-on reset. A host-driven ATtiny
  reset is optional.

### Interrupt policy

Bring up every device by polling:

- Hold `INTR` and `NMI` inactive.
- Leave 16550 and VERA interrupt outputs disconnected or route them only to test points.

Add interrupt priority and acknowledge logic only after polling is reliable.
The finished standalone PCB includes a local 8259A-compatible PIC or equivalent
CPLD, its data and register interface, the CPU interrupt-acknowledge connection,
and separate inputs for every peripheral request. It does not rely on the future
backplane for vector generation. See
[INTERRUPT_ARCHITECTURE.md](../hardware/INTERRUPT_ARCHITECTURE.md#individual-80888086-pcb-wiring)
for the 8088 and 8086 low-byte-lane differences and the complete signal list.

## 8088 Breadboard

### Recommended part and clock

For the AMD parts currently available, start with the `P8088-2` at 5MHz. It is
the faster 8MHz speed grade and has more margin than the standard `D8088`. The
`P` and `D` prefixes primarily distinguish molded-plastic and hermetic packages.

Use the now-available **CP82C84A** on each x86 board, with a 15 MHz 5V
canned oscillator for a 5 MHz CPU clock. This supersedes the direct square
clock and 74HCT04 arrangement. Start the 8086 at 5 MHz only if its speed grade
supports it. One CP82C84A is needed per machine, two for simultaneous builds;
the 15 MHz source must be obtained separately if not already available.

### CP82C84A wiring (both machines)

Use the 18-pin PDIP connections below:

| Pin | Signal | Connection |
|---:|---|---|
| 18, 9 | VCC, GND | +5V, GND; 0.1uF across pins |
| 14 | EFI | 15 MHz oscillator output |
| 13 | F/C | +5V |
| 17, 16 | X1, X2 | GND, unconnected respectively |
| 1 | CSYNC | GND |
| 8 | CLK | CPU CLK: 5 MHz, approximately one-third high |
| 2, 12 | PCLK, OSC | Unconnected initially |
| 11 | /RES | MCP1319M RESET_N |
| 10 | RESET | CPU RESET |
| 3, 4 | /AEN1, RDY1 | GND, +5V initially |
| 7, 6 | /AEN2, RDY2 | +5V, GND respectively; disable second path |
| 15 | /ASYNC | GND: two-stage READY synchronization |
| 5 | READY | CPU READY |

Peripheral reset stays on the supervisor outputs. Never join CP82C84A RESET
and MCP1319M RESET_H. Later replace the RDY1 high strap with active-high
decoder ready; account for synchronization latency when designing waits.
Keep the CPU clock running during waits. Check clock, reset, and READY before
the first ROM fetch.

Alternatively use a 15 MHz parallel fundamental crystal with two load
capacitors chosen for its load specification; strap F/C and EFI low. Populate
only one source option. See the
[Renesas datasheet](https://www.renesas.com/en/document/dst/82c84a-datasheet).

Both AMD parts are dynamic NMOS CPUs. Keep the clock running and within the
data-sheet period limits. Do not single-step them by stopping the clock; insert
READY wait states while the clock continues.

### Minimal chip set

- AMD P8088-2
- MCP1319M, 4.6V threshold and approximately 200ms delay, on a SOT-23-5 adapter
- normally-open reset pushbutton from MCP1319M `/MR` to GND
- one CP82C84A and one 15 MHz 5V canned oscillator
- two 74HCT573 address latches
- one 74HCT245 data transceiver
- one GAL22V10 fixed decoder
- one 512K x 8 SRAM
- one 32K x 8 EEPROM
- 16550 UART and its existing baud-rate clock
- 8255, ATtiny, and VERA added after serial output works

### CPU straps

```text
MN/MX     -> +5V                         minimum mode
READY     <- CP82C84A READY (pin 5)
TEST      -> GND                         WAIT continues when TEST is low
HOLD      -> GND
INTR      -> 10k pulldown
NMI       -> 10k pulldown
CLK       <- CP82C84A CLK (pin 8), 5 MHz
RESET     <- CP82C84A RESET (pin 10)
VCC       -> +5V
both GND  -> GND
```

Leave `HLDA`, `SS0`, and `INTA` unconnected initially. Bring `INTA` to a test
point for later interrupt-controller work.

### Address and data demultiplexing

```text
CPU AD0-AD7 --------+--> low 74HCT573 D0-D7
                    +<-> 74HCT245 A0-A7

CPU ALE -------------> both 74HCT573 LE pins
both 573 /OE --------> GND

low 573 Q0-Q7 -------> system A0-A7

CPU A16/S3-A19/S6 ---> high 74HCT573 D0-D3
high 573 Q0-Q3 ------> system A16-A19
unused high-latch D inputs -> GND

CPU A8-A15 ----------> system A8-A15

74HCT245 B0-B7 <-----> system D0-D7
74HCT245 DIR <--------- CPU DT/R   (high = CPU transmits)
74HCT245 /OE <--------- CPU /DEN
```

A16-A19 must be latched. They carry address during T1 and segment-status bits
during the remainder of the cycle. A8-A15 remain address outputs for the full
cycle and do not require latching on a compact breadboard.

### Minimal memory and I/O map

```text
00000-7FFFF   512 KiB SRAM
80000-F7FFF   open/unmapped
F8000-FFFFF   32 KiB boot EEPROM

I/O 0020-003F   16550 UART, A0-A2 select registers
I/O 0040-005F   8255, A0-A1 select registers
I/O 0060-007F   VERA, A0-A4 select registers
I/O 0080-00DF   reserved
```

The minimal GAL may ignore I/O A15-A8, reproducing the Z80 board's mirrored
low-byte port decode. The ideal CPLD should prove that A15-A8 are zero.

### Memory wiring

```text
SRAM A0-A7    <- latched A0-A7
SRAM A8-A15   <- CPU A8-A15
SRAM A16-A18  <- latched A16-A18
SRAM D0-D7   <-> system D0-D7
SRAM /CE      <- /RAM_CS
SRAM /OE      <- CPU /RD
SRAM /WE      <- CPU /WR

EEPROM A0-A7  <- latched A0-A7
EEPROM A8-A14 <- CPU A8-A14
EEPROM D0-D7  -> system D0-D7
EEPROM /CE    <- /ROM_CS
EEPROM /OE    <- CPU /RD
EEPROM /WE    -> +5V
```

The 8088 minimum-mode pin is `IO/M`: high means I/O and low means memory. Do
not reuse 8086 equations with this signal; the 8086's corresponding `M/IO`
polarity is the opposite.

Conceptual GAL equations use address-space status to establish chip select
before `/RD` or `/WR` becomes active:

```text
MEM_SPACE = !IO_M;
IO_SPACE  =  IO_M;

!RAM_CS  = MEM_SPACE & !A19;
!ROM_CS  = MEM_SPACE & A19 & A18 & A17 & A16 & A15;

!UART_CS = IO_SPACE & !A7 & !A6 &  A5;
!PPI_CS  = IO_SPACE & !A7 &  A6 & !A5;
!VERA_CS = IO_SPACE & !A7 &  A6 &  A5;
```

`/RD` and `/WR` qualify the actual transfer at each device. A passive or HALT
status may leave a chip select asserted at a stale address, but neither device
strobe is active, so no transfer occurs. If completely cycle-clean selects are
required, decode `SS0`, `DT/R`, and `IO/M` in the ideal CPLD rather than delaying
chip select until `/RD` or `/WR`.

### Peripheral wiring

```text
16550 D0-D7 <-> system D0-D7
16550 A0-A2  <- latched A0-A2
16550 /CS2   <- /UART_CS; tie CS0 and CS1 high
16550 /IOR   <- CPU /RD
16550 /IOW   <- CPU /WR

8255 D0-D7  <-> system D0-D7
8255 A0-A1   <- latched A0-A1
8255 /CS     <- /PPI_CS
8255 /RD     <- CPU /RD
8255 /WR     <- CPU /WR

VERA D0-D7  <-> level-shifted system D0-D7
VERA A0-A4   <- level-shifted latched A0-A4
VERA /CS     <- level-shifted /VERA_CS
VERA /RD     <- level-shifted CPU /RD
VERA /WR     <- level-shifted CPU /WR
```

The UART baud clock remains independent of the CPU clock. Retain the clock for
which the existing divisor value was chosen.

### Boot ROM

The reset fetch occurs at physical `FFFF0`. With the EEPROM at `F8000-FFFFF`,
place a far jump at EEPROM offset `7FF0`:

```asm
; Physical FFFF0
jmp far F800h:0000h
```

The ROM entry must initialize `DS`, `SS`, and `SP` before calling C code. A
useful first stack is in low RAM, for example `SS=0000`, `SP=7FFE`.

### Ideal 8088 additions

- Replace the fixed GAL with a new ATF1504AS image that fully decodes ports,
  generates controlled wait states, records ROM/diagnostic state, and exposes
  spare decoded selects.
- Buffer A8-A15 and the latched address bus with 74HCT244 devices.
- Keep CP82C84A RDY1 high initially; synchronize later wait requests through
  this chip rather than driving CPU READY directly.
- Add a timeout/fault LED for cycles that select no device.
- Use software far-memory copies for RAM above 64KiB instead of recreating the
  current 16KiB hardware bank window. Add a compatibility window only if the
  common bank-object ABI actually requires it.
- Add interrupt logic after polling, preferably an 8259A or a small CPLD
  priority/acknowledge implementation.

## 8086 Breadboard

### Important differences from 8088

The 8086 requires a real 16-bit memory system for normal instruction fetches.
Do not build it with only one 8-bit SRAM or one EEPROM. It also multiplexes
AD0-AD15 and multiplexes `/BHE` with status, so it needs more latches than the
8088.

The 8086 minimum-mode signal is `M/IO`: high means memory and low means I/O.
This is the opposite polarity and name order from the 8088 `IO/M` signal.

### Minimal chip set

- 8086 or 80C86 in minimum mode
- MCP1319M, 4.6V threshold and approximately 200ms delay, on a SOT-23-5 adapter
- normally-open reset pushbutton from MCP1319M `/MR` to GND
- one CP82C84A and one 15 MHz 5V canned oscillator for initial 5 MHz operation
- three 74HCT573 address/byte-enable latches
- two 74HCT245 system-data transceivers
- GAL22V10 for a coarse fixed map, or preferably ATF1504AS
- two 512K x 8 SRAMs, one per byte lane
- two 32K x 8 EEPROMs, one per byte lane
- existing 8-bit peripherals attached to a deliberately selected byte lane

### CPU straps

Use the same initial policy as the 8088:

```text
MN/MX -> +5V
READY <- CP82C84A READY (pin 5)
CLK   <- CP82C84A CLK (pin 8), 5 MHz
TEST  -> GND
HOLD  -> GND
INTR  -> 10k pulldown
NMI   -> 10k pulldown
RESET <- CP82C84A RESET (pin 10)
```

An 80C86/8086 READY input is not internally synchronized. Use the CP82C84A
READY output even for zero-wait bring-up, with RDY1 held high initially.

### Address, byte enables, and data bus

```text
CPU AD0-AD7   -> low-address 74HCT573 -> latched A0-A7
CPU AD8-AD15  -> high-address 74HCT573 -> latched A8-A15

CPU A16/S3-A19/S6 -> third 74HCT573 -> latched A16-A19
CPU /BHE/S7       -> third 74HCT573 -> latched /BHE

ALE -> all address-latch LE pins
all latch /OE pins -> GND

CPU AD0-AD7  <-> low 74HCT245 <-> system D0-D7
CPU AD8-AD15 <-> high 74HCT245 <-> system D8-D15
both transceiver DIR <- CPU DT/R
both transceiver /OE <- CPU /DEN
```

### Minimal memory map

```text
00000-7FFFF   512 KiB RAM address range using both byte lanes
80000-EFFFF   open/unmapped
F0000-FFFFF   64 KiB ROM address range using two 32K x 8 EEPROMs
```

For both SRAMs, connect CPU A1-A19 to memory A0-A18. For both EEPROMs,
connect CPU A1-A15 to EEPROM A0-A14.

```text
low SRAM  D0-D7   <-> system D0-D7;  selected when A0=0
high SRAM D0-D7   <-> system D8-D15; selected when latched /BHE=0

low EEPROM D0-D7  -> system D0-D7;   holds bytes at even addresses
high EEPROM D0-D7 -> system D8-D15;  holds bytes at odd addresses
```

Conceptual lane selection establishes memory chip selects from the address and
`M/IO`; `/RD` and `/WR` remain the actual transfer strobes:

```text
MEM_SPACE =  M_IO;
IO_SPACE  = !M_IO;

RAM_RANGE  = MEM_SPACE & !A19;
ROM_RANGE  = MEM_SPACE & A19 & A18 & A17 & A16;

!RAM_LOW_CS  = RAM_RANGE & !A0;
!RAM_HIGH_CS = RAM_RANGE & !BHE_LATCHED;
!ROM_LOW_CS  = ROM_RANGE & !A0;
!ROM_HIGH_CS = ROM_RANGE & !BHE_LATCHED;
```

Writes must only reach SRAM. Hold both EEPROM `/WE` pins high.

### Minimal 8-bit peripheral map

The simplest breadboard attaches every 8-bit peripheral to system D0-D7 and
uses only even byte I/O ports. Device register addresses are therefore spaced
by two:

```text
UART register n: 0020 + (n * 2)    range 0020-002E
8255 register n: 0040 + (n * 2)    range 0040-0046
VERA register n: 0100 + (n * 2)    range 0100-013E
```

Connect CPU latched A1 to device A0, A2 to device A1, and so on:

```text
UART A0-A2 <- CPU latched A1-A3
8255 A0-A1 <- CPU latched A1-A2
VERA A0-A4 <- CPU latched A1-A5
```

Require `A0=0` and latched `/BHE=1` in each peripheral select equation. Issue
byte `IN`/`OUT` instructions only; a word I/O instruction must not select these
8-bit devices.

This map intentionally differs from the 8088/Z80 map. Hide the stride and VERA
base inside `platform_8086.c` and its private I/O wrappers.

### Ideal 8086 peripheral steering

The ideal build can preserve consecutive port numbers by adding a common
8-bit peripheral data bus and steering it to the CPU lane selected by A0 and
`/BHE`:

```text
system D0-D7   <-> 74HCT245 --+
                              +<-> peripheral D0-D7
system D8-D15  <-> 74HCT245 --+
```

The CPLD enables exactly one steering transceiver for a byte I/O cycle and
sets its direction from read/write state. Peripheral address pins then receive
latched CPU A0 upward, permitting the familiar maps:

```text
0020-003F   16550
0040-005F   8255
0060-007F   VERA
```

Never enable both steering transceivers onto the peripheral bus. Reject word
I/O cycles to an 8-bit peripheral.

### Boot ROM

The reset fetch is again physical `FFFF0`, now in the upper 64KiB ROM region.
Split the binary image when programming:

- bytes from even physical addresses go in the low-lane EEPROM;
- bytes from odd physical addresses go in the high-lane EEPROM.

The reset far jump still resides at physical `FFFF0`. The first opcode byte is
in the low EEPROM and the next byte is in the high EEPROM.

### Ideal 8086 additions

- Retain the CP82C84A; increase the source frequency only after checking CPU,
  memory, peripheral, and wait-state timing at the proposed rate.
- Use an ATF1504AS for full 20-bit map decode, byte-lane selects, peripheral
  steering enables, wait states, and diagnostic outputs.
- Buffer A16-A19 and all latched address groups before they fan out across
  multiple breadboards.
- Add a second 512K x 8 SRAM pair or revise the map only if more than the first
  512KiB address range is required; the initial pair already provides 512KiB
  of byte-addressable 16-bit RAM.
- Add an 8259A or CPLD interrupt controller only after polling works.

## VERA and Level Shifting

VERA is part of the ideal configuration for both CPUs, but serial output
must work first. The host side is 5V; many VERA implementations are 3.3V.

Required host signals:

```text
D0-D7     bidirectional
A0-A4     host to VERA
/CS       host to VERA
/RD       host to VERA
/WR       host to VERA
RESET     polarity per module
IRQ       optional, unused during polling bring-up
```

Preferred interface:

- Use a dual-supply, direction-controlled 8-bit translator for D0-D7.
- Use 5V-tolerant 3.3V logic buffers for address and host-to-VERA controls.
- Confirm that any VERA-to-host output meets the chosen 5V buffer's input-high
  threshold.
- Give VERA a local 3.3V regulator, local bulk capacitance, and the clock
  required by the exact module.
- Do not connect 5V address/control outputs directly to a bare 3.3V FPGA.

The active SD path is through VERA registers `1E` and `1F`; a separate
bit-banged SD socket is not required for initial JRE8BOS boot.

## Minimal Versus Ideal Summary

| CPU | Minimal memory | Minimal decode | Ideal programmable logic | 8-bit peripheral attachment |
|---|---|---|---|---|
| 8088 | one SRAM, one EEPROM | GAL22V10 | new ATF1504AS decode/wait controller | direct D0-D7, consecutive I/O ports |
| 8086 | two SRAMs, two EEPROMs | coarse GAL or CPLD | new ATF1504AS with lane and steering control | low lane at even ports with stride 2; ideal build steers both lanes |

Neither CPU needs 6502/Z80-style hardware banking. Use native 20-bit addresses and software far-memory helpers.

## Bring-Up Checklists

### 8088

1. Fit CPU, MCP1319M, reset button, 15 MHz oscillator, CP82C84A, and both
   address latches.
2. Confirm CLK amplitude and RESET timing before fitting memories.
3. Confirm ALE pulses and latched `FFFF0` during the reset fetch.
4. Fit EEPROM and execute a tight ROM loop.
5. Fit SRAM and run walking-bit/address tests below `80000`.
6. Fit the 16550 and print `8088 ROM`.
7. Add 8255, then validate ATtiny `READY`, `DATA`, `LATCH`, and `CLOCK`.
8. Add level-shifted VERA, initialize text, then test VERA SD.

### 8086

1. Confirm all three latches capture AD0-AD15, A16-A19, and `/BHE`.
2. Confirm reset fetches assert both ROM byte lanes at physical `FFFF0`.
3. Verify the ROM image is split into even/odd EEPROM files correctly.
4. Test lower and upper SRAM lanes independently, then word accesses.
5. Fit the UART on the low lane and use even, stride-two byte ports.
6. Add 8255/ATtiny and VERA using the same low-lane rule.
7. Add peripheral lane steering only after the simple mapping works.

## Firmware Consequences

The existing 6502 and Z80 binaries cannot be reused. The 8088 and 8086 need x86 startup, linker placement, I/O primitives, call-gate assembly, and new make targets.

Suggested source layout:

```text
src/platform/8088/
src/platform/8086/
```

The two ports can share most C sources, but their minimal peripheral addressing differs. Keep register stride and lane steering private to platform functions.

First ROMs should be assembly-only diagnostics. Add shared C drivers only after ROM proves RAM and repeatable serial output.

## Compiler Options and Windows 11 Plan

| Option | Host route | Evaluation role |
|---|---|---|
| [Open Watcom v2](https://github.com/open-watcom/open-watcom-v2) | Native Windows host tools | First choice: wcc, wasm, wlink, wlib |
| [IA-16 GCC](https://github.com/tkchia/gcc-ia16) | WSL/Ubuntu route | GNU alternative with far-pointer support |
| Turbo C / Borland C | Historical DOS tools via DOSBox | Legacy option, not the preferred reproducible setup |

Use **wcc**, not wcc386, with explicit `-0` for original 8088/8086 code.
Start small-model experiments with `-ms`; settle segmentation and far-pointer
ABI before porting the OS. Supply custom startup/link directives and runtime;
DOS and PC BIOS services are unavailable on these standalone systems.
[NASM](https://www.nasm.us/) is an additional assembler for first flat ROMs
with `BITS 16` and `CPU 8086`; it is not a C compiler. Use compatible OMF
objects when linking assembly with Watcom C.

Both CPUs share compiler code generation; their platform I/O stride and byte
lanes remain different. Ordinary desktop GCC `-m16` does not target an 8086.
See [planned CPU toolchains](../toolchains/PLANNED_CPU_TOOLCHAINS.md) for installation,
discovery scripts, memory-model decisions, sources, and acceptance checks.
There are no `make 8088` or `make 8086` system targets yet.

## References

- AMD, *8088/8088-2 8-Bit HMOS Microprocessor*, in the 1983 AMD MOS
  Microprocessors and Peripherals data book:
  https://www.bitsavers.org/components/amd/_dataBooks/1983_AMD_MOS_Microprocessors_and_Peripherals.pdf
- Renesas, *80C88 Datasheet*:
  https://www.renesas.com/document/dst/80c88-datasheet
- Renesas, *80C86 Datasheet*:
  https://www.renesas.com/en/document/dst/80c86-datasheet

  (PLCC) https://www.lcsc.com/datasheet/C3232732.pdf
- Renesas, *82C84A Datasheet*:
  https://www.renesas.com/en/document/dst/82c84a-datasheet
- Microchip, *MCP131X/2X Voltage Supervisor*:
  https://ww1.microchip.com/downloads/en/DeviceDoc/MCP131X-2X-Voltage-Supervisor-DS20001985E.pdf
- Local peripheral details: `../completed/6502_MINIMAL_BRINGUP.md`, `../completed/ATTINY_INPUT_ADAPTER_PLAN.md`, `../completed/RTC_PLAN.md`, and `complete/CURRENT_GAL_DECODE.md`.

## Parts List and Quantities

Quantities below are **per complete standalone machine**, not a combined
shopping total. Fit the core first, then the shared peripheral set. The
baseline uses a GAL decoder and polled I/O; optional replacements are separate.
These are planning quantities, not a released PCB BOM. Package adapters,
decoupling, breadboards, and wires must match the actual selected packages and
layout. Existing modules may already contain some supporting parts.

| Core part | 8088 qty | 8086 qty | Notes |
|---|---:|---:|---|
| CPU | 1 | 1 | P8088-2 / speed-qualified 8086 or 80C86 |
| CP82C84A, 18-pin DIP | 1 | 1 | Now available; one per board |
| 15 MHz 5V canned oscillator | 1 | 1 | EFI source; produces 5 MHz CPU clock |
| MCP1319M supervisor | 1 | 1 | 4.6V threshold, approximately 200ms |
| SOT-23-5 to breadboard adapter | 1 | 1 | Supervisor |
| Normally-open reset pushbutton | 1 | 1 | /MR to GND |
| 74HCT573 | 2 | 3 | Address/status latches |
| 74HCT245 | 1 | 2 | Main data bus |
| GAL22V10 | 1 | 1 | CPU-specific image, not current JRE8MMU |
| 512K x 8 SRAM, 5V | 1 | 2 | 8086 pair maps first 512 KiB initially |
| AT28C256 / 32K x 8 EEPROM | 1 | 2 | 8086 even/odd ROM images |
| 10k resistor | 2 | 2 | INTR and NMI pulldowns |

### Shared peripheral and construction set (add to either core)

| Part | Qty per machine | Notes |
|---|---:|---|
| 16550-compatible UART | 1 | Console |
| UART reference oscillator | 1 | Retain frequency used by firmware divisors |
| 5V-compatible USB-to-TTL serial adapter | 1 | TX/RX/GND; verify logic levels, no RS-232 voltages |
| 8255 PPI | 1 | LCD, input adapter, optional RTC |
| ATtiny861A | 1 | Programmed input-adapter firmware |
| 10k resistor | 1 | ATtiny reset pull-up |
| 4.7k resistor | 4 | Two PS/2 clock/data pairs |
| PS/2 mini-DIN socket | 2 | Keyboard and mouse |
| SNES controller socket | 4 | Four adapter ports |
| AVR ISP header, 2 x 3 | 1 | Programming access |
| HD44780-compatible LCD module | 1 | Four-bit interface |
| 10k contrast potentiometer | 1 | LCD contrast |
| LCD backlight resistor | 1 provision | Value per module; omit if module includes limiting |
| VERA module | 1 | Include module-specific clock and SD socket |
| SD card | 1 | VERA storage path |
| Dual-supply direction-controlled 8-bit translator | 1 | VERA data bus; exact part/timing TBD |
| 8-channel 5V-tolerant 3.3V output buffer | 2 | Five addresses, three strobes, reset; spare channels |
| 3.3V regulated supply module | 1 | Sized for selected VERA; omit if carrier includes it |
| 0.1uF ceramic capacitor | 30 provision | One per IC supply pair, including oscillators/translators; increase for modules with extra pairs |
| 10uF-47uF bulk capacitor | 6 provision | One per breadboard power entry; adjust to layout |
| Solderless breadboard | 6 provision | More may be needed for wide memory bus |
| Regulated 5V supply | 1 | Current rating after module load budget |
| Power-entry connector and switch | 1 each | Main supply |
| Jumper wire assortment | 1 set | Short bus and explicit ground links |
| Test header strip | 1 set | Clock, reset, strobes, address/data, READY |
| Package breakout adapter | 1 per non-DIP package | In addition to supervisor adapter above |

### Optional additions and substitutions (per machine)

| Part | Qty | Change to baseline |
|---|---:|---|
| ATF1504AS and package adapter | 1 each | Replace GAL, CPU-specific image; fit/timing still to validate |
| 74HCT244 address buffers | 3 | Up to 20 address bits; optional bus buffering |
| 74HCT245 peripheral steering | 2 | 8086 only, additional to its two main transceivers |
| 8259A-compatible PIC | 1 | Finished interrupt-capable PCB unless implemented in CPLD |
| MCP7940N | 1 | Optional RTC |
| 74LS07 | 1 | RTC open-collector drive |
| 32.768 kHz, 6pF-load crystal | 1 | RTC |
| 10pF / 8.2pF capacitor | 1 each | RTC crystal loads |
| CR2032 and holder | 1 each | RTC backup |
| 4.7k resistor | 2 | RTC SDA/SCL pull-ups |
| 10k resistor | 3 | RTC two drive-input pull-ups and optional MFP pull-up |
| 0.1uF capacitor | 2 | RTC and LS07; add bypass for other optional ICs |
| 15 MHz parallel fundamental crystal | 1 | Alternative to canned source, not additional |
| Crystal load capacitor | 2 | Values selected for crystal load and stray capacitance |

Bench equipment shared across machines: one EEPROM programmer, one suitable
GAL/CPLD programmer, one AVR ISP programmer, one multimeter, and one
oscilloscope or logic analyzer. Keyboard, mouse, display/cable, and up to four
SNES controllers are external accessories, one of each except controllers.
