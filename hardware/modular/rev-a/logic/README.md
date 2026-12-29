# Rev A wait states and programming

Use one CPU card at a time. Install the matching U2 and U4 **as a pair** before applying power. The modular pin assignments differ from the SBC and the earlier modular copper. An old mapper can drive the Z80's request inputs. Program U4 off-board or with the CPU removed and power off during insertion.

| Board | Socket | Source | JEDEC |
|---|---|---|---|
| W65C02S | U2 | [C02BUS](C02BUS.PLD) | [C02BUS](C02BUS.jed) |
| W65C02S | U4 | [WAITC02](WAITC02.PLD) | [WAITC02](WAITC02.jed) |
| Z80 | U2 | [Z80BUS](Z80BUS.PLD) | [Z80BUS](Z80BUS.jed) |
| Z80 | U4 first power | [Z80SAFE](Z80SAFE.PLD) | [Z80SAFE](Z80SAFE.jed) |
| Z80 | U4 one-wait test | [WAITZ80](WAITZ80.PLD) | [WAITZ80](WAITZ80.jed) |
| Shared memory | U1 | [RANGES](RANGES.PLD) | [RANGES](RANGES.jed) |
| Shared memory | U2 | [LANES](LANES.PLD) | [LANES](LANES.jed) |

Use the SBC GAL22V10D-15LP and ATF1504AS-10 PLCC44 grades in the existing CPU sockets. The schematic lists generic 22V10 and faster CPLD values. Use the programmer profile for the actual part. The two memory GALs implement the [existing card equations](../decode.md). Use the byte configuration with either processor.

**Program as a set.** Fit the new LANES in memory U2, C02BUS and WAITC02 on the 6502, or Z80BUS with one Z80 U4 image. Match sockets with the power off. See the [RAM timing and scope plan](ram-timing.md). Both CPU cards use the same memory images. Keep the HCT245s.

## Clock and extension

Fit one 5 V 10 MHz Y1 on the installed CPU card. R1 feeds the free-running bus clock. U4 takes the local oscillator on pin 2. RAM_SEL_N moved to pin 1. DIN C25 goes to pin 34 on both cards. Backplane R8 holds READY_N high. Leave C25 open for baseline operation. An expansion target may pull low with an open-drain output and must release it independently of cycle completion. Two flip-flops sample the low request. Assert early and hold until the target can complete. A late assertion can miss the current transfer or extend the following one.

### W65C02S

The master clock stays at **10 MHz**. A normal transfer takes one 100 ns period. Each inserted wait adds 100 ns to PHI2 high. The modular memory path has a CPU GAL, two memory GALs and two data transceivers. Even before buffer delay, the provisional SRAM read path needs 3 ? 15 ns for decode, 55 ns for the chip and 10 ns of CPU setup. That is 110 ns against a nominal 50 ns unstretched high. See the [timing budget](../decode.md#baseline-without-wait-states).

| Target with READY_N high | Extra periods | PHI2 high | Total cycle | Effective rate if repeated |
|---|---:|---:|---:|---:|
| SRAM read including banked RAM | 2 | 250 ns | 300 ns | 3.33 MHz |
| SRAM write including banked RAM | 3 | 350 ns | 400 ns | 2.50 MHz |
| Boot ROM window | 3 | 350 ns | 400 ns | 2.50 MHz |
| I/O page including mapper | 4 | 450 ns | 500 ns | 2.00 MHz |
| Optional qualified SRAM reads | 0 | 50 ns | 100 ns | 10 MHz |

The supplied WAITC02.jed uses the first four rows. These provisional margins need measurement. The EEPROM and peripherals have different access times. RAM reads and writes can be tuned separately. To test zero-wait reads on a qualified RAM path, set `FASTRAM = 'b'1;` in a working copy and rebuild U4. Keep the same U2. The fast option applies to **all** selected SRAM reads, including banked memory. Only use it with always-ready RAM whose data setup and hold have been measured at the CPU. It cannot wait for a target that first asserts C25 after the rising edge. The present worst-case calculation does not support that option for general use.

U4 pin 25 generates PHI2. One register changes on the rising master edge and a second follows on a selected falling edge. The XOR of their states clocks U1. Only one register can change per edge. The first falling edge may complete an eligible zero-wait read. Longer transfers keep PHI2 high until the selected count and synchronized release. Reset bypasses waits while U2 suppresses strobes.

U4 pin 26 supplies BUS_PHASE to U2 pin 1. Reads run until the falling PHI2 edge. Writes start one master period after PHI2 rises to allow address setup. The single strobe closes nominally 50 ns before PHI2 falls. The CPU holds the address and write data through that interval. Check the actual write edge and data at the memory or peripheral, including the enable and direction of both buffers. Drive C25 low from the address qualifier by the first master rising edge following PHI2 rising, including setup. Hold until ready. Waiting for WR_N can miss the sample. Synchronized release includes a recovery tick. An extension holds the same transaction open. Release C25 independently of the strobe ending.

U4 pin 12 sinks RDY only during an external stall. R2 supplies the high level and the W65C02S can still signal WAI. Ordinary waits use clock extension. The routed master clock, PHI2, BUS_PHASE, RWB, selects, RDY and C25 already reach their destinations. Reprogram U4 to change timing. The SBC uses copper links to select the timing path.

At the CPU check both phase widths (35 ns minimum at 5 V), read setup and hold (10 ns each), address settling and clock skew with a scope. The clock source duty cycle and CPLD feedback delays matter on the short low phase. Check idle reset, reset release and back-to-back writes. See [W65C02S AC timing](https://www.wdc65xx.com/wdc/documentation/w65c02s.pdf#page=25) and [ATF1504AS switching limits](https://ww1.microchip.com/downloads/en/DeviceDoc/ATF1504AS%28L%29-5V-64-Macrocell-CPLD-Data-Sheet-20006580A.pdf#page=10).

### Z80
Use Z80SAFE for initial tests. It requests two waits on all RAM accesses. WAITZ80 requests one on ordinary RAM reads and writes, two on M1 RAM fetches. Both request three on ROM. Normal I/O uses the fifth count tap with the processor's automatic I/O wait and actual request phase determining the added count. Reset, refresh, interrupt acknowledge and overlapping requests bypass WAIT. An unclassified valid memory request uses the long path.

The 10 MHz CPU samples WAIT on falling edges. U4 asserts it from the raw request. The counter advances on falling edges starting at falling T2 for memory. The READY_N input is sampled on that edge and the decision is registered on the following rising edge. Pull C25 low with setup before the falling sample that would otherwise allow completion. Keep it low until ready. Once released, WAIT stays high until the request ends. The high-speed RAM profile requires the first READY_N decision at falling T2. See [Zilog CPU bus timing](https://www.zilog.com/docs/z80/UM0080.pdf).

## Reproduction and limits

Build a copy in a working directory with WinCUPL and its library configured. For each source run `cupl -m1lxfjn -u "%LIBCUPL%" NAME.PLD` in a Windows command prompt. For WAITC02, WAITZ80 and Z80SAFE follow with `fit1504 NAME.tt2 -cupl -device PLCC44 -tech ATF1504AS -JTAG ON`. Keep the PLD pin assignments and compare the fitter pin report to the corresponding [6502](../cpu-6502/pld-pins.csv) or [Z80](../cpu-z80/pld-pins.csv) table. U4 uses local aliases for CPU address, data and memory control. Its pin 43 sees WR_N and pin 44 sees the mapper select. No SBC firmware change is required for wait insertion. Software delays based on instruction counts will take longer.

KiCad 10 previously found zero ERC, DRC, parity or open-net findings on the two CPU projects. These timing changes use the same copper. All three CPLD fits retained the assigned package pins. The fitted 6502 equations passed 768 cycles with FASTRAM off. Both Z80 profiles passed 126 requests each with varying startup, M1, ordinary memory, I/O, external holds, refresh, interrupt acknowledge and gaps. The Z80 bank check covered 1,024 combinations of overlay, enable, bank, address quadrant and request state. The four GAL fuse maps passed 9,472 exhaustive input vectors and 960 cross-device cases including preselection with idle strobes, lane widths, reset and conflicting enables. These are functional checks at ideal edges. See the [hardware qualification steps](ram-timing.md#bench-acceptance).

Before release, scope reset and clock startup, C25 rise time, clock skew and transceiver turnaround with the intended slot load. For 6502 verify the reset vector, one write pulse per access, data hold at PHI2 falling and RDY recovery through R2. For Z80 verify WAIT setup at falling T2 and Tw, the shortest gap between requests, M1 read setup, refresh and I/O. Check SRAM write data at WE release, mapper capture, UART and PPI widths at the destination pins. Verify ROM disable and bank writes separately. Actual part timing, programming readback and operation on hardware remain open.
