# Proposed Rev A programmable logic

Use the [fitted logic and clock guide](logic/README.md) with the [6502](cpu-6502/pld-pins.csv), [Z80](cpu-z80/pld-pins.csv) and [memory](memory/pld-pins.csv) pin tables. The tables describe the PCB nets. The CUPL equations use local aliases for U4.

The pseudocode below uses 1 for logic high. A suffix of _N indicates assertion at zero. A qualified write is the only operation that can pull the SRAM write input low.

## SBC compatibility

The [software register map](../../../docs/ABI.md) stays the same. The SBC GAL selects devices directly. In the modular computer U2 qualifies the CPU cycle and controls the data transceiver, U3 decodes the slot address and U4 handles the bank registers. The memory card generates the physical chip enables.

For example, the [standalone 6502 GAL](../../../src/firmware/IO/6502/6502Decoder.PLD) selects the UART on pin 18. [Rev A U2](cpu-6502/pld-pins.csv) drives ROM_SEL_N there. The [standalone Z80 GAL](../../../src/firmware/IO/Z80/Z80Decoder.PLD) drives ROM select on pin 23. [Rev A Z80 U2](cpu-z80/pld-pins.csv) uses pin 23 for RD_N. Use the modular images for U2 and U4. They preserve the SBC register map.

| Select | 6502 | Z80 | Rev A hardware |
|---|---|---|---|
| IOSEL0_N | $FE00 | $00 | CPU U4, bank control |
| IOSEL1_N | $FE20 | $20 | Console U11 pin 14, UART |
| IOSEL2_N, A4=0 | $FE40 | $40 | Console U14 pin 15 to U12 pin 6, PPI 1 |
| IOSEL2_N, A4=1 | $FE50 | $50 | Console U14 pin 14 to U13 pin 6, PPI 2 |
| IOSEL3_N | $FE60 | $60 | Video U4 pin 3 to J23 pin 13, VERA |

Both CPUs put CA5, CA6 and CA7 on U3 inputs 1, 2 and 3. Active IOREQ_N on pin 4 enables the 74HCT138. Its pins 15 through 12 drive the four selects above. The two I/O cards require BE0_N low. Reset inhibits the console selects. The register index uses A0..A2 on the UART, A0..A1 on either PPI and A0..A4 on VERA. Unused low bits mirror the smaller register files within each allocation. Use these [serial checks](io.md) after validating the PLDs.

## W65C02 card

U2 uses BUS_PHASE at pin 1 and RWB at pin 2. CA15 through CA8 arrive at pins 3 through 10. U4 feeds ROM_OFF to pin 11. RESET_N enters at pin 13. Keep ROM selection and address translation stable before enabling the memory chips.

~~~text
io_page = CA[15:8] == 0xFE
mem = RESET_N and not io_page
io  = RESET_N and BUS_PHASE and io_page
read  = RESET_N and BUS_PHASE and RWB
write = RESET_N and BUS_PHASE and not RWB
boot  = RESET_N and not io_page and CA15 and not ROM_OFF
ram   = RESET_N and not io_page and not boot
ack   = false
~~~

MEMREQ_N is an early address qualifier. BUS_PHASE gates the data strobes. It opens at PHI2 rising for reads and one master period later for writes. The bank window is below the ROM. BUS_PHASE follows the rising edge of PHI2 and closes one master half-period early on writes. The [U4 profile](logic/README.md) extends PHI2 high per target. Check reset-vector reads at FFFC and FFFD before testing the overlay latch. Review 6502 address setup and write hold at both ends of PHI2. W65C02S and earlier NMOS processors have different socket requirements.

## Z80 card

U2 receives clock, RD, WR, memory request, I/O request, M1, refresh, CA15, ROM_OFF and RESET_N on pins 1 through 10. The first implementation uses polled I/O or IM 1 with interrupt hardware checked separately. It does not supply IM 2 vectors.

~~~text
read_strobe  = not RDB and WRB
write_strobe = not WRB and RDB
valid = RESET_N and (read_strobe or write_strobe)
mem = RESET_N and not MREQB and IORQB and RFSH_N and (RDB or WRB)
io  = valid and MREQB and not IORQB and M1_N
read  = (mem or io) and read_strobe
write = (mem or io) and write_strobe
boot  = RESET_N and not MREQB and RFSH_N and not CA15 and not ROM_OFF
ram   = RESET_N and not MREQB and RFSH_N and not boot
ack   = RESET_N and not IORQB and not M1_N
~~~

Z80 U4 translates the bank window directly from BANK_EN, ROM_DISABLED and CA15..14 ahead of MREQ. Only a valid memory request grants access. Check that refresh and interrupt acknowledge never enable SRAM, EEPROM or ordinary peripheral reads. Z80 interrupt acceptance and reset clock count require independent tests.

## Common CPU outputs

Use RD_N and WR_N to count transfers. MEMREQ_N may precede a transfer or stay low between adjacent memory operations. See the [shared card timing](logic/ram-timing.md).

| U2 pin | Signal | Output equation |
|---:|---|---|
| 23 | RD_N | NOT read |
| 22 | WR_N | NOT write |
| 21 | MEMREQ_N | NOT mem |
| 20 | IOREQ_N | NOT io |
| 19 | RAM_SEL_N | NOT ram |
| 18 | ROM_SEL_N | NOT boot |
| 17 | PREFIX | boot |
| 16 | DATA_OE_N | NOT (read OR write) |
| 15 | INTACK_N | NOT ack |
| 14 | DIR | 6502 inverted RWB, Z80 qualified write |

U3 uses CA5..CA7 and IOREQ_N to select one of eight 32-byte windows. U4 captures control writes using IOSEL0_N and WR_N. A0..A13 remain byte addresses. The mapper supplies A14..A18. The final five buffered bits replicate PREFIX. The shared memory card cannot see ROM_OFF. Its only indication of boot overlay is the physical address.

U4 now combines wait timing with the bank mapper. Check the path from the CPU strobe through U2, U3, U4, the bus buffers and the memory card. Verify data hold through the end of writes to IOSEL0_N. If decoder output skew changes the mapper while a write is still active, revise the timing before testing RAM writes.

## SBC parts and the 10 MHz prototype

Use the existing [6502 assembly notes](../../sbc/6502/assembly.csv) and [Z80 assembly notes](../../sbc/Z80/assembly.csv) for the fitted grades of shared parts. The notes on U15, U16 and U18 take precedence over the generic schematic names. The [SBC timing review](../../sbc/Power-and-timing.md) links the part data. The cards also add buffers, multiplexers and memory decoders that the original SBCs do not use.

| SBC part | Rev A location | Review assumption |
|---|---|---|
| U10 | CPU U1 | W65C02S -14 or Z84C0010PEG, one installed |
| U15 | CPU U2 | GAL22V10D-15LP. Fit one design per processor. |
| U16 | CPU U4 | ATF1504AS-10 PLCC44. Fit the CPU-specific modular image. |
| U17 | Memory U8 | AS6C4008-55PCN, 55 ns |
| U18 | Memory U9 | AT28C256-15, 150 ns. Program off board. |
| U11, U12, U13 | Console U11, U12, U13 | PC16550D and two M82C55A-2s |

Both CPU cards use U4 pin 2 for the 10 MHz oscillator and pin 1 for RAM_SEL_N. U4 pin 12 serves RDY or WAIT_N. The four 22V10s and two CPU-specific CPLDs have fitted designs. Treat 15 ns per GAL as a provisional single-pass delay.

### Baseline without wait states

For comparison, these budgets model the earlier direct 10 MHz CPU path with no inserted waits and 50 percent duty. The [wait engines](logic/README.md) lengthen those windows. Measure the complete path on the assembled boards.

- **6502.** The address path through banking, HCT244, HCT157, RAM and two HCT245s takes an estimated 248 ns from PHI2 falling through CPU setup. Check chip select, output enable and both buffer enables in parallel. The shared memory U1 and U2 can start selection in the low phase. A short I/O strobe still needs independent qualification.
- **Z80.** The first opcode fetch samples at rising T3, 150 ns after falling T1. After allowing 55 ns for MREQ and 25 ns of input setup, at most 70 ns remain before additional logic. Even the 150 ns ROM chip-enable time alone exceeds that budget. The modular memory request now precedes the data strobe when possible. Check M1 separately from ordinary memory, I/O and refresh.
- **Both CPUs.** Take the latest of valid address through the mapper and memory mux, chip enable through the two GALs, and output enable through RD_N. Add the actual buffer data, enable and turnaround delays, bus settling and processor setup as appropriate. Check minimum write pulse, address and data hold at the receiving chip. Verify reset, the ROM-off write, bank changes and absence of contention during direction changes. A slower oscillator can increase available read time. It cannot guarantee write hold.

U4 pin 12 joins R2 and the processor on each card. DIN C25 can extend the default timing. Leave memory JP1 open and check the reset vector with a scope. Use the [serial test](io.md) before adding video.

## Memory U1 and U2

U1 sees bus A15..A23 on pins 1..9, WIDE on 10, MEMREQ_N on 11 and RESET_N on 13. Pins 23 and 22 drive RAM_WIN_N and ROM_WIN_N.

~~~text
request = RESET_N and not MEMREQ_N
RAM_WIN_N = not (request and (A23..20 == 0) and (WIDE or not A19))
ROM_WIN_N = not (request and ((not WIDE and A23..16 == F8)
                              or (WIDE and A23..16 == FF)))
~~~

U2 sees RAM_WIN_N, ROM_WIN_N, BE0_N, BE1_N, RD_N, WR_N, WIDE and RESET_N on pins 1 through 8. Mutually exclusive grants prevent bus contention. With both strobes inactive only SRAM chip select may be active. Two simultaneous assertions inhibit SRAM CE, writes and data buffers. A byte request to an unpopulated high lane enables no device.

~~~text
r = RESET_N and not RD_N and WR_N
w = RESET_N and RD_N and not WR_N
lo = not BE0_N
hi = WIDE and not BE1_N
early = RESET_N and not RAM_WIN_N and ROM_WIN_N and (RD_N or WR_N)
ram = not RAM_WIN_N and ROM_WIN_N and (r or w)
rom = RAM_WIN_N and not ROM_WIN_N and r

23  RAM_L_N    = not (early and lo)
22  ROM_L_N    = not (rom and lo)
21  RAM_H_N    = not (early and hi)
20  ROM_H_N    = not (rom and hi)
19  RAM_WE_N   = not (ram and (lo or hi) and w)
18  BUF_L_N    = not ((ram or rom) and lo)
17  BUF_H_N    = not ((ram or rom) and hi)
16  TO_RAM     = w
~~~

U10 and U13 face the bus on their A sides. Direction high sends data to local chips. SRAM and EEPROM OE_N use RD_N, and the EEPROM write pins stay at +5 V. IOSEL0_N never selects the shared memory directly. Verify timing against the populated [address mux](https://assets.nexperia.com/documents/data-sheet/74HC_HCT157.pdf) and [transceiver](https://www.ti.com/lit/ds/symlink/sn74hct245.pdf). Verify the 68000 adapter concept against the [68000 bus cycles](https://www.nxp.com/docs/en/reference-manual/MC68000UM.pdf) before assigning processor-side pins.
