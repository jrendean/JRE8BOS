# 8088, 8086, and 68000 Breadboard Bring-Up

Date: 2026-10-24

Project: JRE8BOS

Status: Breadboard design plan; PLD equations, ROM images, and CPU platform
ports still need implementation and hardware validation

## Scope

This document describes self-contained breadboard computers, not the proposed
modular backplane. Each CPU gets its own clock/reset and bus glue while reusing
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

The first milestone for every CPU is deliberately small:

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
`ATTINY_INPUT_ADAPTER_PLAN.md`. It is not part of the CPU bus and should only
meet the CPU through these PPI signals.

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
| Z80 `/RESET` | `RESET_N` |
| W65C02S `RESB` | `RESET_N` |
| 8088/8086 `RESET` | `RESET_H` |
| GAL or MMU CPLD `RESET_N` | `RESET_N` |
| 8255 `RESET` | `RESET_H` |
| conventional 16550 `MR` | `RESET_H` |
| ATtiny `/RESET` | `RESET_N` only if system-wide reset is desired |

The MCP1319M therefore replaces the separate active-high/active-low supervisor
choices and the reset-polarity inverter on the Z80, 6502, 8088, and 8086
boards. On the 68000 board, use two 2N3904 open-collector stages described in
the 68000 section to keep `/RESET` and `/HALT` isolated.

Reset-only parts per CPU board are:

| CPU | Reset parts |
|---|---|
| Z80 | MCP1319M, SOT-23-5 adapter, pushbutton, 0.1uF capacitor |
| W65C02S | MCP1319M, SOT-23-5 adapter, pushbutton, 0.1uF capacitor |
| 8088 | MCP1319M, SOT-23-5 adapter, pushbutton, 0.1uF capacitor |
| 8086 | MCP1319M, SOT-23-5 adapter, pushbutton, 0.1uF capacitor |
| 68000 | common parts plus two 2N3904s and four 4.7k resistors |

Building one board for each CPU therefore requires five MCP1319Ms, five
adapter boards, five pushbuttons, five supervisor bypass capacitors, two
2N3904s, and four 4.7k resistors. Each board still needs the normal bypass
capacitors for its other ICs.

- Adapt VERA reset polarity according to the exact module. Do not assume every
  VERA carrier exposes the same polarity or already contains power-on reset.
- The ATtiny normally performs its own power-on reset. A host-driven ATtiny
  reset is optional.

### Interrupt policy

Bring up every device by polling:

- Hold 8088/8086 `INTR` and `NMI` inactive.
- Hold 68000 `IPL2-IPL0` high (`111`, no interrupt).
- Leave 16550 and VERA interrupt outputs disconnected or route them only to
  test points.

Add interrupt priority and acknowledge logic only after polling is reliable.

## 8088 Breadboard

### Recommended part and clock

For the AMD parts currently available, start with the `P8088-2` at 5MHz. It is
the faster 8MHz speed grade and has more margin than the standard `D8088`. The
`P` and `D` prefixes primarily distinguish molded-plastic and hermetic packages.

An 82C84/8284 is convenient but not mandatory. For this particular
`P8088-2-at-5MHz` build, a 5MHz oscillator with approximately 50% duty cycle
meets the published minimum high- and low-pulse widths. Buffer a TTL-output
oscillator through a 74HCT04 so the CPU clock receives a fast, near-5V swing.
Do not use a 5MHz, 50% clock with the standard D8088; use a proper divide-by-three
clock or reduce a square clock to approximately 2.5-3MHz.

Both AMD parts are dynamic NMOS CPUs. Keep the clock running and within the
data-sheet period limits. Do not single-step them by stopping the clock; insert
READY wait states while the clock continues.

### Minimal chip set

- AMD P8088-2
- MCP1319M, 4.6V threshold and approximately 200ms delay, on a SOT-23-5 adapter
- normally-open reset pushbutton from MCP1319M `/MR` to GND
- 5MHz canned oscillator and one 74HCT04 clock buffer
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
READY     -> +5V                         no wait states initially
TEST      -> GND                         WAIT continues when TEST is low
HOLD      -> GND
INTR      -> 10k pulldown
NMI       -> 10k pulldown
CLK       <- buffered 5MHz oscillator
RESET     <- MCP1319M RESET_H (pin 3)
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
- Keep READY high by default, but synchronize any asynchronous wait request
  before it reaches the CPU.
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
- data-sheet-compliant CPU clock; an 82C84 is preferred for a full-speed NMOS
  part, while a conservative square clock may be used only after its high/low
  widths are checked against the exact speed grade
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
READY -> +5V
TEST  -> GND
HOLD  -> GND
INTR  -> 10k pulldown
NMI   -> 10k pulldown
RESET <- MCP1319M RESET_H (pin 3)
```

An 80C86/8086 READY input is not internally synchronized. Tying it permanently
high is safe for zero-wait bring-up; a later peripheral-generated READY path
must be synchronized to the CPU clock.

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

- Use an 82C84/8284 clock and READY synchronizer at the selected full clock
  rate.
- Use an ATF1504AS for full 20-bit map decode, byte-lane selects, peripheral
  steering enables, wait states, and diagnostic outputs.
- Buffer A16-A19 and all latched address groups before they fan out across
  multiple breadboards.
- Add a second 512K x 8 SRAM pair or revise the map only if more than the first
  512KiB address range is required; the initial pair already provides 512KiB
  of byte-addressable 16-bit RAM.
- Add an 8259A or CPLD interrupt controller only after polling works.

## 68000 Breadboard

### Bus consequences

An original MC68000 has a 16-bit data bus and cannot dynamically convert a
normal word fetch into two external 8-bit transfers. The minimal system
therefore requires two SRAMs and two EEPROMs.

The CPU exposes A1-A23 rather than A0. `/UDS` selects D15-D8 at an even byte
address, and `/LDS` selects D7-D0 at an odd byte address. The 68000 is
big-endian:

- the byte at an even address occupies D15-D8;
- the byte at the following odd address occupies D7-D0.

### Minimal chip set

- MC68000 or compatible 64-pin device
- MCP1319M, 4.6V threshold and approximately 200ms delay, on a SOT-23-5 adapter
- normally-open reset pushbutton from MCP1319M `/MR` to GND
- two 2N3904 NPN transistors, two 4.7k base resistors, and two 4.7k output
  pull-ups for the CPU reset inputs
- conservative oscillator appropriate for the exact CPU suffix, starting at
  4MHz, plus a clock buffer if needed
- GAL22V10 coarse decoder and DTACK generator
- two 512K x 8 SRAMs
- two 32K x 8 EEPROMs
- 16550, 8255, and VERA on the lower byte lane
- pull-ups on every active-low asynchronous input

No address latches are required because the 68000 address and data buses are
not multiplexed.

### Reset and CPU straps

Keep the CPU `/RESET` and `/HALT` nets separate. Drive each with its own 2N3904
open-collector stage from the MCP1319M active-high output:

```text
MCP1319M pin 3 RESET_H --+-- 4.7k --> Q1 base
                         |
                         +-- 4.7k --> Q2 base

Q1 collector -----------+----------> CPU /RESET
                        |
                       4.7k
                        |
                       +5V
Q1 emitter ------------------------> GND

Q2 collector -----------+----------> CPU /HALT
                        |
                       4.7k
                        |
                       +5V
Q2 emitter ------------------------> GND
```

Do not simply short `/RESET` and `/HALT` together. The CPU can assert `/RESET`
when executing the RESET instruction; keeping the nets separate prevents that
operation from unintentionally asserting `/HALT`. Check the actual E-B-C pin
order for the selected 2N3904 manufacturer; TO-92 pinouts are not universally
interchangeable. The MCP1319M's approximately 200ms assertion comfortably
exceeds the 68000 power-on reset requirement.

Use MCP1319M `RESET_N` directly for active-low GAL/MMU reset inputs and
`RESET_H` directly for active-high peripheral resets such as 8255 `RESET` and
the conventional 16550 `MR`. The transistor collectors are reserved for the
68000 CPU `/RESET` and `/HALT` pins.

Initial inactive inputs:

```text
/BR       -> 4.7k pull-up
/BGACK    -> 4.7k pull-up
/BERR     -> 4.7k pull-up
/VPA      -> 4.7k pull-up
IPL0-IPL2 -> 4.7k pull-ups
/DTACK    <- GAL decoder, or GND only for the earliest controlled ROM test
```

Leave `BG`, `E`, and `/VMA` unconnected initially. Bring function-code outputs
`FC0-FC2` and interrupt-acknowledge-related signals to test points for later
expansion.

### Minimal map without ROM overlay

```text
000000-00FFFF   64 KiB boot ROM
010000-0FFFFF   open/unmapped
100000-1FFFFF   1 MiB RAM from two 512K x 8 SRAMs

E00001-E0000F   16550 registers, odd addresses, stride 2
E00101-E00107   8255 registers, odd addresses, stride 2
E00201-E0023F   VERA registers, odd addresses, stride 2
E00301          reserved memory-control register
```

For SRAM, connect CPU A1-A19 to memory A0-A18. For EEPROM, connect CPU A1-A15
to memory A0-A14.

```text
upper SRAM D0-D7  <-> CPU D15-D8; selected with /UDS
lower SRAM D0-D7  <-> CPU D7-D0;  selected with /LDS

upper ROM D0-D7   -> CPU D15-D8;  stores even-address bytes
lower ROM D0-D7   -> CPU D7-D0;   stores odd-address bytes
```

The initial supervisor-stack pointer at ROM addresses `000000-000003` should
point near the top of RAM, for example `001FFFFC`. The initial program counter
at `000004-000007` should point inside ROM, for example `00000100`.

Because the vector table remains in ROM in this minimal map, exception vectors
cannot be changed at runtime. This is acceptable for the first serial monitor,
but the ideal build should use an overlay.

### 68000 peripheral strobes

Attach all 8-bit peripherals to D7-D0 and access them at odd addresses. Device
register pins skip the absent CPU A0:

```text
UART A0-A2 <- CPU A1-A3
8255 A0-A1 <- CPU A1-A2
VERA A0-A4 <- CPU A1-A5
```

Generate active-low peripheral strobes from the selected device, `/AS`,
`/LDS`, and `R/W`:

```text
read  = selected & !AS & !LDS &  RW;
write = selected & !AS & !LDS & !RW;
```

Use these as `/IOR` and `/IOW` for the 16550 and as `/RD` and `/WR` for the
8255 and VERA. Software must use byte operations at `base + 2*n`.

### DTACK

The CPU waits until `/DTACK` is asserted. For initial ROM-waveform testing,
grounding `/DTACK` creates the fastest possible cycles, but it also makes every
unmapped access appear successful. Replace that shortcut before running a
monitor.

The minimal GAL should assert `/DTACK` combinationally only when `/AS` is low
and one valid ROM, RAM, UART, PPI, VERA, or control select is active. If no
device is selected, `/DTACK` remains high and the CPU waits. Provide a reset or
HALT button during this phase because a bad address can otherwise hang the bus.

The ideal CPLD should add a clocked timeout that asserts `/BERR` for an
unmapped or nonresponding cycle. Follow the MC68000 timing requirements when
asserting and releasing `/DTACK`, `/BERR`, and `/HALT`.

### Ideal ROM overlay and map

The original 68000 has no vector-base register, so writable vectors ultimately
need RAM at address zero. Use a reset-default ROM overlay plus permanent aliases:

```text
Reset state:
000000-00FFFF   boot ROM overlay
100000-1FFFFF   RAM alias, entire 1 MiB SRAM
E00000-E0FFFF   peripheral/control region
F00000-F0FFFF   permanent boot-ROM mirror

After overlay disable:
000000-0FFFFF   RAM
100000-1FFFFF   optional RAM alias retained during bring-up
E00000-E0FFFF   peripheral/control region
F00000-F0FFFF   permanent boot-ROM mirror
```

The reset vector stored in the low ROM overlay should set the initial PC to the
permanent ROM mirror, such as `00F00100`. Boot code then:

1. runs from the permanent ROM mirror;
2. copies the vector table to the RAM alias beginning at `100000`;
3. writes the overlay-disable control register at `E00301`;
4. verifies that the same SRAM bytes now appear at address zero;
5. loads or starts the resident system in RAM.

Implement the overlay bit, full decode, lane selects, DTACK generation, and
timeout/BERR logic in a new ATF1504AS PLD. The existing JRE8MMU equations are
not a starting image for this wiring beyond their general set-on-write control
concept.

### Ideal 68000 additions

- Use address buffers for A1-A23 and two 74HCT245/74F245-class data
  transceivers when the bus spans several breadboards.
- Use registered ATF1504AS timing for overlay control and bus-error timeout;
  keep ordinary SRAM and ROM data strobes combinational where timing requires.
- Add a proper interrupt-level encoder. Convert the 16550 and VERA requests
  into one or more active-low `IPL` levels, and provide autovector response or
  a vector-producing interrupt controller.
- Add a bus-cycle LED or logic-analyzer header for `/AS`, `/UDS`, `/LDS`,
  `R/W`, `/DTACK`, `/BERR`, and `/RESET`.
- Keep VERA level shifting local to the VERA module so the main 16-bit memory
  bus remains a 5V domain.

## VERA and Level Shifting

VERA is part of the ideal configuration for all three CPUs, but serial output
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
| 68000 | two SRAMs, two EEPROMs | GAL with DTACK | new ATF1504AS overlay/DTACK/BERR controller | D7-D0 at odd MMIO addresses with stride 2 |

None of these CPUs needs 6502/Z80-style hardware banking to reach the fitted
RAM. Use native wider addresses or software far-memory helpers. Only add a
16KiB compatibility window if measurements and the eventual shared ABI justify
the extra hardware.

## Bring-Up Checklists

### 8088

1. Fit CPU, MCP1319M, reset button, oscillator, HCT clock buffer, and both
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

### 68000

1. Verify clock and the separate open-collector `/RESET` and `/HALT` waveforms.
2. Confirm the first four word bus cycles fetch the two initial longwords from
   ROM addresses `0-3` and `4-7`.
3. Verify the loaded SSP points into fitted RAM and the loaded PC points into
   ROM.
4. Start with controlled `/DTACK`, then replace any grounded shortcut with GAL
   device-qualified DTACK.
5. Test upper and lower RAM byte lanes, followed by word and longword accesses.
6. Fit the 16550 on D7-D0 and print `68000 ROM` using odd, stride-two MMIO.
7. Add the 8255/ATtiny and VERA.
8. Implement and test the ideal ROM overlay before enabling writable runtime
   exception vectors.

## Firmware Consequences

The existing 6502 and Z80 binaries cannot be reused. Each new architecture
needs CPU startup, linker placement, I/O primitives, call-gate assembly, and a
new make target.

Suggested source layout:

```text
src/platform/8088/
src/platform/8086/
src/platform/68000/
```

The 8088 and 8086 can share most C sources, but their minimal peripheral
addressing differs. Keep register stride and lane steering private to the
platform functions. The 68000 port must also account for big-endian data and
32-bit native addresses.

First ROMs should be assembly-only diagnostics. Do not begin with the complete
filesystem and resident OS. Add the shared C drivers after the ROM can prove
RAM and emit repeatable serial text.

## References

- AMD, *8088/8088-2 8-Bit HMOS Microprocessor*, in the 1983 AMD MOS
  Microprocessors and Peripherals data book:
  https://www.bitsavers.org/components/amd/_dataBooks/1983_AMD_MOS_Microprocessors_and_Peripherals.pdf
- Renesas, *80C88 Datasheet*:
  https://www.renesas.com/document/dst/80c88-datasheet
- Renesas, *80C86 Datasheet*:
  https://www.renesas.com/en/document/dst/80c86-datasheet
- Renesas, *82C84A Datasheet*:
  https://www.renesas.com/en/document/dst/82c84a-datasheet
- NXP/Freescale, *M68000 8-/16-/32-Bit Microprocessors User's Manual*:
  https://www.nxp.com/docs/en/reference-manual/MC68000UM.pdf
- Microchip, *MCP131X/2X Voltage Supervisor*:
  https://ww1.microchip.com/downloads/en/DeviceDoc/MCP131X-2X-Voltage-Supervisor-DS20001985E.pdf
- Local peripheral details: `6502_MINIMAL_BRINGUP.md`,
  `ATTINY_INPUT_ADAPTER_PLAN.md`, `RTC_PLAN.md`, and
  `CURRENT_GAL_DECODE.md`.
