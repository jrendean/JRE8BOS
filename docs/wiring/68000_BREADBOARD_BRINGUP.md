# 68000 Breadboard Bring-Up

Date: 2026-10-24

Project: JRE8BOS

Status: Breadboard design plan; PLD equations, ROM images, and the 68000 platform port still need implementation and hardware validation

## Scope

This document describes self-contained breadboard computers, not the proposed
modular backplane. The 68000 gets its own clock/reset and bus glue while reusing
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

The first milestone is deliberately small:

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

Use `RESET_N` for active-low GAL/MMU reset and `RESET_H` for active-high peripheral reset. The 68000 CPU requires the two isolated open-collector `/RESET` and `/HALT` drivers described below.

The board needs one MCP1319M, its SOT-23-5 adapter, a pushbutton, a 0.1uF supervisor bypass capacitor, two 2N3904s, and four 4.7k resistors.

- Adapt VERA reset polarity according to the exact module. Do not assume every
  VERA carrier exposes the same polarity or already contains power-on reset.
- The ATtiny normally performs its own power-on reset. A host-driven ATtiny
  reset is optional.

### Interrupt policy

Bring up every device by polling:

- Hold `IPL2-IPL0` high (`111`, no interrupt).
- Leave 16550 and VERA interrupt outputs disconnected or route them only to test points.

Add interrupt priority and acknowledge logic only after polling is reliable.
The finished standalone PCB includes a local CPLD that accepts each peripheral
request separately, encodes `/IPL2-/IPL0`, detects the CPU-space interrupt-
acknowledge cycle from `FC2-FC0` and `/AS`, and asserts `/VPA` for an autovector.
It does not rely on the future backplane for this function. See
[INTERRUPT_ARCHITECTURE.md](../hardware/INTERRUPT_ARCHITECTURE.md#individual-68000-pcb-wiring)
for the required nets, pull-ups, and test points.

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

VERA is part of the ideal 68000 configuration, but serial output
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
| 68000 | two SRAMs, two EEPROMs | GAL with DTACK | new ATF1504AS overlay/DTACK/BERR controller | D7-D0 at odd MMIO addresses with stride 2 |

The 68000 does not need 6502/Z80-style hardware banking. Use its native 24-bit address bus.

## Bring-Up Checklist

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

The existing 6502 and Z80 binaries cannot be reused. The 68000 needs CPU startup, linker placement, MMIO primitives, call-gate assembly, and a new make target.

Suggested source layout:

```text
src/platform/68000/
```

The port must account for big-endian data, byte-lane strobes, and 32-bit native addresses.

The first ROM should be an assembly-only diagnostic. Add shared C drivers only after ROM proves RAM and repeatable serial output.

## Compiler Options and Windows 11 Plan

| Option | Host route | Evaluation role |
|---|---|---|
| [m68k-elf GCC + Binutils](https://github.com/ddraig68k/m68k-elf-toolchain) | Windows cross-toolchain package; WSL fallback | First bare-metal C evaluation choice |
| [vbcc](http://www.compilers.de/vbcc.html) + [vasm](http://sun.hasenbraten.de/vasm/) + [vlink](http://sun.hasenbraten.de/vlink/) | Windows host packages; current downloads need verification | Main alternative, Motorola assembly syntax |

Set GCC `-m68000 -ffreestanding -fno-builtin` explicitly, with custom startup
and linker layout. Audit runtime helpers for original-68000 instructions.
The available Windows GCC releases must be version-pinned and tested locally;
package availability does not establish Windows 11 validation. vbcc likewise
needs a custom bare-metal configuration, not the default Amiga/Atari runtime.

GNU as or vasm can assemble first ROM diagnostics. EASy68K is an educational
assembler/simulator, not a C compiler. Emit and inspect the linked map before
splitting even/odd ROM bytes according to this plan's big-endian lane wiring.
See [planned CPU toolchains](../toolchains/PLANNED_CPU_TOOLCHAINS.md) for setup, sources,
optional discovery scripts, ABI checks, and the port acceptance sequence.
There is no `make 68000` system target yet.

## References

- NXP/Freescale, *M68000 8-/16-/32-Bit Microprocessors User's Manual*:
  https://www.nxp.com/docs/en/reference-manual/MC68000UM.pdf
- Microchip, *MCP131X/2X Voltage Supervisor*:
  https://ww1.microchip.com/downloads/en/DeviceDoc/MCP131X-2X-Voltage-Supervisor-DS20001985E.pdf
- Local peripheral details: `../completed/6502_MINIMAL_BRINGUP.md`, `../completed/ATTINY_INPUT_ADAPTER_PLAN.md`, `../completed/RTC_PLAN.md`, and `complete/CURRENT_GAL_DECODE.md`.

## Parts List and Quantities

Baseline: one standalone 4 MHz 68000, fixed GAL map, polled peripherals, and
two-byte-lane memory. Quantities are per machine. Optional replacements are
listed separately. These planning quantities require final package, timing,
and breadboard-layout checks before construction.

| Core part | Qty | Notes |
|---|---:|---|
| MC68000, compatible 64-pin part | 1 | Speed grade qualified for chosen clock |
| 4 MHz 5V oscillator | 1 | Initial CPU clock |
| 74HCT04 | 1 provision | Clock buffer if oscillator drive needs it; verify CPU timing |
| MCP1319M supervisor | 1 | 4.6V threshold, approximately 200ms |
| SOT-23-5 breadboard adapter | 1 | Supervisor |
| Normally-open reset button | 1 | /MR to GND |
| 2N3904 | 2 | Separate /RESET and /HALT sinks |
| 4.7k resistor | 11 | Two base, two reset/halt pull-up, seven inactive CPU-input pull-ups |
| GAL22V10 | 1 | Decode, strobes, qualified DTACK; fit to validate |
| 512K x 8 SRAM | 2 | 1 MiB, upper/lower lanes |
| AT28C256 EEPROM | 2 | 64 KiB, even/odd image halves |

Optional ideal upgrades: one ATF1504AS plus one package adapter replaces the
GAL for overlay, interrupt encoding/autovector, and timeout/BERR logic; three
74HCT244s buffer 23 address bits; two 74HCT245s buffer 16 data bits. Add one
0.1uF capacitor per added supply pair. No address latches are needed.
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
