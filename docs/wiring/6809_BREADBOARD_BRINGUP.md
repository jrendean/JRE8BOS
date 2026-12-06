# MC68B09P Breadboard Bring-Up

Date: 2026-10-30

Project: JRE8BOS

Status: Proposed breadboard design; decoder equations, ROM image, toolchain, and
6809 platform port still need implementation and hardware validation

## Scope and Recommended First Build

This plan is for the 40-pin DIP MC68B09P. The `B` speed grade supports a 2 MHz
bus. The MC6809 contains its own oscillator circuit and provides `E` and `Q`
bus clocks; it is not wired like the externally clocked MC6809E.

Build the first machine in this order:

1. CPU, power, reset, and an external oscillator only.
2. EEPROM at the top of memory with a reset-vector loop.
3. 64 KiB of physical SRAM and ROM-overlay control.
4. 16550 serial output.
5. 8255, ATtiny input adapter, and buffered RTC connection.
6. VERA text output and then VERA SD access.
7. `STAGE0.BIN`, `SYSTEM.BIN`, transient apps, and optional banked RAM.

For initial bring-up, use an 8 MHz canned oscillator into `EXTAL` and ground
`XTAL`. The oscillator frequency is four times the bus frequency, so this
produces a 2 MHz `E` bus. A 4 MHz oscillator gives a conservative 1 MHz bus and
is a useful fallback while debugging. A canned oscillator removes crystal
loading, startup, and breadboard-layout uncertainty.

Do not populate every peripheral at once. A ROM loop and one serial character
are much easier failure boundaries than a complete system.

## Electrical Rules

- Use a regulated +5V supply.
- Place a 0.1uF ceramic bypass capacitor directly at every IC power pair.
- Add 10uF to 47uF bulk capacitance where power enters each breadboard.
- Join split breadboard power rails explicitly and keep ground connections
  short.
- Keep the oscillator, CPU clock pins, and their ground return together.
- Pull every inactive asynchronous CPU input to a defined level; never depend
  on an unconnected TTL input reading high.
- Use 4.7k to 10k pull-ups for inactive-low control inputs.
- Use 74HCT logic for 5V TTL-compatible glue. Do not substitute 74HC without
  checking input-high thresholds for every device driving it.
- The VERA module is a 3.3V device. Use the same proven level-shifting policy as
  the existing machines; do not connect 5V CPU outputs directly to an
  unprotected VERA input.
- Buffer long address, data, or clock nets if the breadboard grows beyond a
  compact CPU/ROM/RAM build.

## MC68B09P Pin Connections

The following is the top view of the DIP package. Signal names beginning with
`/` are active low.

| Pin | Signal | Initial connection |
|---:|---|---|
| 1 | VSS | GND |
| 2 | /NMI | 10k pull-up to +5V; optional test point |
| 3 | /IRQ | 10k pull-up to +5V; later UART/shared interrupt input |
| 4 | /FIRQ | 10k pull-up to +5V; leave unused initially |
| 5 | BS | Output; test point only initially |
| 6 | BA | Output; test point only initially |
| 7 | VDD | +5V with 0.1uF to pin 1 |
| 8-20 | A0-A12 | Address bus A0-A12 |
| 21 | A13 | Address bus A13 |
| 22 | A14 | Address bus A14 |
| 23 | A15 | Address bus A15 |
| 24 | D7 | Data bus D7 |
| 25 | D6 | Data bus D6 |
| 26 | D5 | Data bus D5 |
| 27 | D4 | Data bus D4 |
| 28 | D3 | Data bus D3 |
| 29 | D2 | Data bus D2 |
| 30 | D1 | Data bus D1 |
| 31 | D0 | Data bus D0 |
| 32 | R/W | Read/high, write/low bus-control output |
| 33 | /DMA/BREQ | 10k pull-up to +5V; no DMA initially |
| 34 | E | Bus-clock output; decoder/strobe timing and test point |
| 35 | Q | Quadrature clock output; test point initially |
| 36 | MRDY | 10k pull-up to +5V; do not use wait states initially |
| 37 | /RESET | Active-low reset from supervisor |
| 38 | EXTAL | External oscillator input for recommended build |
| 39 | XTAL | GND when an external oscillator drives EXTAL |
| 40 | /HALT | 10k pull-up to +5V; optional test point |

`BA` and `BS` describe the processor bus state and are useful for debugging or
future DMA arbitration. They do not need pull-ups because they are outputs.

### Interrupt policy

Keep `/NMI`, `/IRQ`, and `/FIRQ` high for the first ROM and RAM tests. Add an
interrupt source only after RAM, stack initialization, and all top-of-memory
vectors are known to work. The 16550 can later use `/IRQ`; reserve `/FIRQ` for a
source that genuinely benefits from the shorter fast-interrupt path.

The finished standalone PCB should route UART IRQ, ATtiny `READY`, level-shifted
VERA IRQ, and optional RTC/expansion requests separately into its GAL/CPLD. The
logic produces the combined active-low `/IRQ`; a board timer may drive `/FIRQ`
through a separate mask/force path. Keep the existing 10 kOhm pull-ups and add
test pads on all raw requests plus CPU `/IRQ`, `/FIRQ`, and `/NMI`. Full wiring
and software constraints are in
[INTERRUPT_ARCHITECTURE.md](../hardware/INTERRUPT_ARCHITECTURE.md#individual-mc68b09p-pcb-wiring).

## Clock

### Recommended external-oscillator wiring

```text
8 MHz 5V oscillator

VCC -> +5V
GND -> GND
OUT -> MC68B09P pin 38 EXTAL

MC68B09P pin 39 XTAL -> GND
0.1uF directly across oscillator VCC/GND
```

Expected measurements with reset asserted or released:

```text
EXTAL, pin 38     8 MHz
E, pin 34         2 MHz
Q, pin 35         2 MHz, quadrature phase relative to E
```

If an 8 MHz oscillator is unavailable or timing is uncertain, use 4 MHz first
and expect 1 MHz at `E` and `Q`.

### Crystal option

A parallel-resonant crystal may instead be connected between `EXTAL` and
`XTAL`, but it is the second-choice breadboard configuration. Select the two
load capacitors from the crystal manufacturer's specified load capacitance:

```text
C1 approximately C2 approximately 2 * (CL - estimated stray capacitance)
```

Do not copy an arbitrary capacitor value from the MCP7940N's 32.768 kHz
crystal circuit; this is a different oscillator. Keep the crystal and load
capacitors immediately beside pins 38 and 39. Confirm oscillation indirectly at
the buffered `E` and `Q` outputs rather than attaching a normal low-impedance
probe directly to the crystal pins.

## Reset

Use the same MCP1319M reset-supervisor approach as the other planned systems.
Select the 5V threshold version with an approximately 200 ms delay so the
oscillator and supply are stable before the CPU runs.

```text
MCP1319M

pin 1 /RST -> MC68B09P pin 37 /RESET
pin 2 VSS  -> GND
pin 3 RST  -> active-high peripheral RESET where required
pin 4 /MR  -> normally-open pushbutton to GND
pin 5 VDD  -> +5V

0.1uF between pins 5 and 2
```

The 8255 uses active-high `RESET`; drive it from the supervisor's `RST` output.
Check the exact reset polarity of the fitted 16550 variant before connecting
its master-reset pin.

Hardware reset must also clear the ROM-disable latch so every reset restores
the EEPROM at the reset vectors.

## Memory Architecture

The CPU has a flat 64 KiB address space. The recommended final arrangement is
full physical RAM plus a reset-time ROM overlay:

| CPU range | At reset | After ROM disable |
|---|---|---|
| `$0000-$3FFF` | SRAM | SRAM |
| `$4000-$7FFF` | SRAM, or optional bank window | SRAM, or optional bank window |
| `$8000-$FDFF` | EEPROM overlay | SRAM |
| `$FE00-$FEFF` | I/O, no memory selected | I/O, no memory selected |
| `$FF00-$FFFF` | EEPROM overlay, including vectors | SRAM |

Use two 62256 SRAMs for exactly 64 KiB, or one larger SRAM with unused high
address pins tied to defined levels. Use an AT28C256 EEPROM for the 32 KiB ROM
overlay. A decoder or CPLD must guarantee that RAM and EEPROM never drive the
data bus together.

For the first ROM-only test, it is acceptable to fit just 32 KiB EEPROM at
`$8000-$FFFF` and 32 KiB SRAM at `$0000-$7FFF`. Add overlay/reclaim logic only
after the basic bus works.

### ROM reclaim sequence

The ideal decoder contains a reset-cleared, set-only `ROM_DISABLED` bit:

1. Reset maps EEPROM over high SRAM.
2. ROM initializes the CPU and loads `STAGE0.BIN` into low RAM.
3. Stage zero runs entirely below `$8000` and writes bit 0 to `$FE00`.
4. EEPROM is deselected and high SRAM becomes visible.
5. Stage zero loads `SYSTEM.BIN` into resident RAM and initializes the RAM
   vector table before enabling interrupts.
6. Hardware reset clears `ROM_DISABLED` and restores EEPROM visibility.

The latch should be set-only in software. Only reset should re-enable ROM; an
accidental write must not remove the code currently executing in high RAM.

### Reset and interrupt vectors

The EEPROM image must provide these big-endian 16-bit vectors:

| Address | Vector |
|---|---|
| `$FFF0-$FFF1` | Reserved |
| `$FFF2-$FFF3` | SWI3 |
| `$FFF4-$FFF5` | SWI2 |
| `$FFF6-$FFF7` | FIRQ |
| `$FFF8-$FFF9` | IRQ |
| `$FFFA-$FFFB` | SWI |
| `$FFFC-$FFFD` | NMI |
| `$FFFE-$FFFF` | RESET |

Point unused vectors at a safe handler, not erased EEPROM. The reset handler
must initialize a stack before calling code that uses it. Before ROM is
disabled, stage zero or the resident loader must arrange valid vectors in the
underlying RAM image.

### Optional banked data RAM

The first 6809 port does not need banking to boot. The eventual platform should
nevertheless implement the common JRE8BOS bank API so games and large data
files behave like they do on the 6502 and Z80.

The preferred optional window is `$4000-$7FFF`, matching the Z80's 16 KiB
logical window. An ATF1504AS can hold the page register and select 16 KiB pages
from a 512 KiB SRAM. Keep this behind the existing resident bank service; apps
must not depend on the physical page-register format.

## I/O Map

The 6809 uses memory-mapped I/O. Retain the existing 6502 slot layout so shared
C drivers need only a 6809 MMIO backend:

| Range | Device |
|---|---|
| `$FE00-$FE1F` | memory control and future bank registers |
| `$FE20-$FE3F` | 16550 UART; A0-A2 select its registers |
| `$FE40-$FE4F` | 8255 PPI 1; A0-A1 select its registers |
| `$FE50-$FE5F` | 8255 PPI 2; A0-A1 select its registers |
| `$FE60-$FE7F` | VERA; A0-A4 select registers `$00-$1F` |
| `$FE80-$FEFF` | reserved |

Fully decode A15-A8 for the `$FE` page. At minimum, decode the slot address
bits needed to ensure only one chip select is active. Mirroring inside a slot is
acceptable only when it matches the table above.

### Bus strobes

The 6809 presents the address before the active portion of `E`; memory and
peripheral read/write strobes must be qualified with `E` and `R/W`.

Conceptually:

```text
READ_ACTIVE  = selected AND E AND R/W
WRITE_ACTIVE = selected AND E AND NOT R/W
```

Generate each device's active-low `/OE`, `/WE`, `/RD`, or `/WR` form in the
decoder. Do not connect `R/W` alone to a write strobe because address-decode
transitions outside the valid bus phase can cause false writes.

Tie EEPROM `/WE` high in normal operation. SRAM `/OE` and `/WE`, UART `/IOR`
and `/IOW`, and PPI `/RD` and `/WR` should all be selected only during their
valid `E` phase.

Start with `MRDY` tied high and parts fast enough for a 2 MHz bus. Wait-state
generation can be added after the exact CPU mask and timing are known. A bad
`MRDY` implementation is harder to diagnose than using a conservative clock.

## Decoder Choices

### Minimal GAL build

A GAL22V10 can provide:

- high-ROM and low/high-RAM selects;
- the `$FE00` page exclusion;
- UART, PPI, and VERA slot selects;
- `E`-qualified read and write strobes; and
- a small external flip-flop for ROM-disable state.

This is suitable for proving the CPU but may run short of product terms once
ROM overlay, two PPIs, VERA, and banking are combined.

### Preferred ATF1504AS build

Use a new 6809-specific ATF1504AS image for:

- reset-cleared ROM overlay state;
- exact I/O decoding;
- `E`-qualified strobes;
- optional 16 KiB bank-page state;
- future wait-state generation; and
- debug outputs for ROM/RAM/I/O selects.

Do not reuse `JRE8MMU.PLD` unchanged. Its inputs and timing assumptions belong
to the existing 6502/Z80 hardware.

## Peripheral Connections

### 16550 console

```text
16550 D0-D7  <-> CPU D0-D7
16550 A0-A2  <- CPU A0-A2
16550 select <- decoder UART select
16550 /IOR   <- E-qualified UART read
16550 /IOW   <- E-qualified UART write
16550 reset  <- correct-polarity supervisor reset
16550 IRQ    -> test point initially; later CPU /IRQ through suitable logic
```

Retain the known-good UART reference clock and line interface from the existing
machines. Begin with polled serial I/O.

### 8255, input adapter, LCD, and RTC

The tested PPI allocation can be reused unchanged:

```text
8255 PB4 -> ATtiny HOST_LATCH
8255 PB5 -> ATtiny HOST_CLOCK
8255 PC0 <- ATtiny HOST_DATA
8255 PC1 <- ATtiny HOST_READY

8255 PB0 -> 74LS07 -> MCP7940N SCL
8255 PB1 -> 74LS07 -> MCP7940N SDA
8255 PC2 <- MCP7940N SDA sense
8255 PC3 <- MCP7940N SCL sense

8255 PA0-PA3 and PC5-PC7 -> HD44780 LCD interface
```

Use the pull-ups and open-collector wiring in
[`../completed/RTC_PLAN.md`](../completed/RTC_PLAN.md). The CPU never drives I2C pins
directly. Reuse the ATtiny wiring in
[`../completed/ATTINY_INPUT_ADAPTER_PLAN.md`](../completed/ATTINY_INPUT_ADAPTER_PLAN.md).

### VERA

Connect CPU A0-A4 to VERA register address A0-A4 and provide the full
`$FE60-$FE7F` register window. Use proper 5V-to-3.3V level translation on every
CPU-driven signal and a 3.3V-to-5V-compatible path on VERA outputs. Reuse the
current driver's register model, including SD data/control at offsets `$1E`
and `$1F`.

Leave VERA IRQ disconnected or at a test point until its software vector and
electrical interface are implemented.

## Parts List and Quantities

Baseline: one standalone MC68B09P with two 62256 SRAMs, AT28C256 ROM,
ATF1504AS overlay/decode, polled UART, and the peripheral set below. Quantities
are per machine. This fixes one of the memory/decoder alternatives for planning;
PLD fitting and hardware timing remain unvalidated. Construction quantities
are allowances; final adapters and bypass counts follow selected packages.

| Core part | Qty | Notes |
|---|---:|---|
| MC68B09P | 1 | Internal clock-generation version, not 6809E |
| 8 MHz 5V canned oscillator | 1 | 2 MHz E/Q bus |
| MCP1319M supervisor | 1 | 5V threshold option, approximately 200ms |
| SOT-23-5 breadboard adapter | 1 | Supervisor |
| Normally-open reset button | 1 | /MR to GND |
| 62256 SRAM | 2 | 64 KiB physical RAM |
| AT28C256 EEPROM | 1 | 32 KiB boot overlay |
| ATF1504AS and package adapter | 1 each | New 6809-specific logic |
| 10k resistor | 7 | /NMI, /IRQ, /FIRQ, /DMA/BREQ, MRDY, /HALT, /RESET pull-ups |

Optional core alternatives: one 4 MHz oscillator replaces the 8 MHz part for
1 MHz bus operation; one GAL22V10 plus one 74HCT74 reset-cleared overlay latch
replaces the CPLD for a reduced build, subject to equation fitting. A single
512K x 8 SRAM can replace both 62256s with revised decode/banking. Do not add
alternative memory parts to the baseline count.
### Shared peripheral and construction set (add to the core)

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


### Optional RTC set

| Part | Qty | Notes |
|---|---:|---|
| MCP7940N | 1 | Battery-backed I2C RTC |
| 74LS07 | 1 | Open-collector SCL/SDA drive |
| 32.768 kHz, 6pF-load crystal | 1 | RTC timebase |
| 10pF and 8.2pF capacitor | 1 each | Crystal loads per RTC plan |
| CR2032 and holder | 1 each | Backup supply |
| 4.7k resistor | 2 | SDA/SCL pull-ups |
| 10k resistor | 3 | Two drive inputs; third for optional MFP |
| 0.1uF capacitor | 2 | RTC and buffer bypass |

One EEPROM programmer, one suitable PLD programmer, one AVR ISP programmer,
one multimeter, and one oscilloscope or logic analyzer serve the whole bench.
External accessories: one keyboard, one mouse, one display/cable, and up to
four SNES controllers.
## Bring-Up Tests

### 1. Power, reset, and clock

With EEPROM, SRAM, and peripherals removed:

- verify +5V and ground at the CPU;
- verify `/RESET` remains low during power stabilization and then rises cleanly;
- verify 8 MHz at `EXTAL`;
- verify 2 MHz at `E` and `Q`; and
- verify `/HALT`, `/DMA/BREQ`, `MRDY`, and interrupt inputs are high.

### 2. Reset-vector ROM

Fit EEPROM with a reset vector pointing to a short loop. The loop may write a
changing pattern to an unused address so A0-A15 and D0-D7 can be observed. Check
that reset fetches `$FFFE` and `$FFFF` and then fetches the target address.

### 3. RAM

Initialize a stack in known RAM and run walking-one, walking-zero, address, and
checkerboard tests. Test the lowest page, every address-line boundary, and the
top of each installed RAM region.

### 4. ROM overlay

Run stage code from low RAM, set the ROM-disable register, and prove that high
RAM becomes readable and writable. Then press reset and prove the EEPROM reset
vector returns. Check that no memory responds in `$FE00-$FEFF` except the
selected I/O device.

### 5. Serial

Fit only the 16550 and print `JRE8BOS (6809)` using polled output. Exercise all
eight UART registers enough to catch A0-A2 wiring swaps.

### 6. Remaining peripherals

Add one subsystem at a time:

1. 8255 register read/write and input-adapter handshake.
2. Buffered I2C and MCP7940N status.
3. VERA register test and text output.
4. VERA SD sector read.
5. Stage-zero load, resident system load, shell, and transient apps.
6. Optional bank-page test and `BANK.COM`.

## Software-Port Plan

Use the existing platform structure:

```text
src/platform/6809/common/
src/platform/6809/rom/
src/platform/6809/stage0/
src/platform/6809/sys/
src/platform/6809/app/
```

The port should include:

- compiler and assembler selection, with repeatable installation documented in
  `GETTING_STARTED.md`;
- ROM, stage-zero, resident-system, and transient-app linker layouts;
- startup code, stack/direct-page initialization, and vector handlers;
- 6809 boot-service vectors and app OS-call stubs;
- MMIO console, VERA, PPI, and I2C backends;
- platform build and size-validation targets; and
- hardware smoke tests equivalent to the current 6502/Z80 tests.

CMOC plus LWTOOLS is the first evaluation choice, not yet a committed OS toolchain. Before selecting a
toolchain, compile representative FAT, shell, and app code and verify code size,
custom linker placement, assembly interoperation, and a stable calling
convention.

The 6809 is big-endian. Audit every serialized FAT field, byte-pair helper,
structure-layout assumption, pointer cast, and app ABI record. On-disk FAT data
remains little-endian and must always be accessed through explicit conversion
helpers. Keep the semantic OS API common while allowing the binary vector and
call-stub layout to be CPU-specific.

## Decisions to Make Before Schematics or PCBs

- GAL22V10 plus external overlay latch, or one ATF1504AS from the beginning.
- Two 62256 SRAMs, one larger flat SRAM, or a 512 KiB part that also supplies
  banked pages.
- Whether the first build runs at 1 MHz or the full 2 MHz bus rate.
- Exact 5V/3.3V VERA level shifters and direction control.
- 6809 C compiler and app calling convention.
- Whether `/IRQ` is dedicated to the UART or combined with future sources.
- Physical breadboard grouping and test headers before wiring long buses.

## Compiler Options and Windows 11 Plan

| Option | Host route | Evaluation role |
|---|---|---|
| [CMOC](http://sarrazip.com/dev/cmoc.html) + [LWTOOLS](https://www.lwtools.ca/) | WSL2 recommended; Cygwin alternative | First C evaluation choice; CMOC is a C-like subset |
| [GCC6809](https://github.com/jmatzen/gcc6809) | Source-build route, preferably WSL | Alternative; pin fork, version, and runtime |
| [vbcc](http://www.compilers.de/vbcc.html), 6809 backend | Verify host package and target libraries | Further comparison candidate |

Use LWASM alone for initial ROM diagnostics. LWTOOLS has Windows downloads;
this does not establish that CMOC has an equivalent ready-made native package.
Use CMOC's generic target rather than a CoCo ROM/library assumption. The first
evaluation choice is provisional until FAT/shell code size, language support,
startup, linker placement, and assembly ABI have been tested.

See [planned CPU toolchains](../toolchains/PLANNED_CPU_TOOLCHAINS.md) for Windows layout,
WSL discovery commands, alternatives, sources, and the build acceptance checklist.
There is no `make 6809` target yet.

## References

- Motorola, *MC6809-MC6809E Microprocessor Programming Manual* and MC6809
  data-sheet material: pinout, clocks, vectors, and bus timing.
- Existing project contracts in [`../ABI.md`](../ABI.md),
  [`../MEMORY_LAYOUT.md`](../MEMORY_LAYOUT.md), and
  [`MODULAR_BACKPLANE_SYSTEM.md`](MODULAR_BACKPLANE_SYSTEM.md).

