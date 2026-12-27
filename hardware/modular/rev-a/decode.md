# Proposed Rev A programmable logic

This is a pin-bound functional specification. The schematic uses separate parts for the two CPUs. Verify product-term fits, polarity, clock setup and hold, transfer delay and reset defaults before programming. Keep all bus control outputs combinational. Use the [W65C02 table](cpu-6502/pld-pins.csv), [Z80 table](cpu-z80/pld-pins.csv) and [memory table](memory/pld-pins.csv) for physical pins. All three tables come directly from the KiCad netlists.

The pseudocode below uses 1 for logic high. A suffix of _N indicates assertion at zero. A qualified write is the only operation that can pull the SRAM write input low.

## W65C02 card

U2 uses PHI2 at pin 1 and RWB at pin 2. CA15 through CA8 arrive at pins 3 through 10. U4 feeds ROM_OFF to pin 11. RESET_N enters at pin 13. Keep ROM selection and address translation stable before enabling the memory chips.

~~~text
io_page = CA[15:8] == 0xFE
mem = RESET_N and PHI2 and not io_page
io  = RESET_N and PHI2 and io_page
read  = (mem or io) and RWB
write = (mem or io) and not RWB
boot  = RESET_N and not io_page and CA15 and not ROM_OFF
ram   = RESET_N and not io_page and not boot
ack   = false
~~~

The bank window is below the ROM. Start with slow clock modules. Check reset-vector reads at FFFC and FFFD before testing the overlay latch. Review 6502 address setup and write hold at both ends of PHI2. W65C02S and earlier NMOS processors have different socket requirements.

## Z80 card

U2 receives clock, RD, WR, memory request, I/O request, M1, refresh, CA15, ROM_OFF and RESET_N on pins 1 through 10. The first implementation uses polled I/O or IM 1 with interrupt hardware checked separately. It does not supply IM 2 vectors.

~~~text
read_strobe  = not RDB and WRB
write_strobe = not WRB and RDB
valid = RESET_N and (read_strobe or write_strobe)
mem = valid and not MREQB and IORQB and RFSH_N
io  = valid and MREQB and not IORQB and M1_N
read  = (mem or io) and read_strobe
write = (mem or io) and write_strobe
boot  = RESET_N and not MREQB and RFSH_N and not CA15 and not ROM_OFF
ram   = RESET_N and not MREQB and RFSH_N and not boot
ack   = RESET_N and not IORQB and not M1_N
~~~

Check that refresh and interrupt acknowledge never enable SRAM, EEPROM or ordinary peripheral reads. Z80 interrupt acceptance and reset clock count require independent tests.

## Common CPU outputs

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
| 14 | DIR | write |

U3 uses CA5..CA7 and IOREQ_N to select one of eight 32-byte windows. U4 captures control writes using IOSEL0_N and WR_N. A0..A13 remain byte addresses. The mapper supplies A14..A18. The final five buffered bits replicate PREFIX. The shared memory card cannot see ROM_OFF. Its only indication of boot overlay is the physical address.

The U4 pinout follows the repository PLD. The CPU-specific decoder at U2 is new. Check the path from the CPU strobe through U2, U3, U4, the bus buffers and the memory card. Verify data hold through the end of writes to IOSEL0_N. If decoder output skew changes the mapper while a write is still active, revise the timing before testing RAM writes.

## Memory U1 and U2

U1 sees bus A15..A23 on pins 1..9, WIDE on 10, MEMREQ_N on 11 and RESET_N on 13. Pins 23 and 22 drive RAM_WIN_N and ROM_WIN_N.

~~~text
request = RESET_N and not MEMREQ_N
RAM_WIN_N = not (request and (A23..20 == 0) and (WIDE or not A19))
ROM_WIN_N = not (request and ((not WIDE and A23..16 == F8)
                              or (WIDE and A23..16 == FF)))
~~~

U2 sees RAM_WIN_N, ROM_WIN_N, BE0_N, BE1_N, RD_N, WR_N, WIDE and RESET_N on pins 1 through 8. Mutually exclusive grants prevent bus contention. Both strobes asserted together or both deasserted give an idle bus. A byte request to an unpopulated high lane enables no device.

~~~text
r = RESET_N and not RD_N and WR_N
w = RESET_N and RD_N and not WR_N
lo = not BE0_N
hi = WIDE and not BE1_N
ram = not RAM_WIN_N and ROM_WIN_N and (r or w)
rom = RAM_WIN_N and not ROM_WIN_N and r

23  RAM_L_N    = not (ram and lo)
22  ROM_L_N    = not (rom and lo)
21  RAM_H_N    = not (ram and hi)
20  ROM_H_N    = not (rom and hi)
19  RAM_WE_N   = not (ram and (lo or hi) and w)
18  BUF_L_N    = not ((ram or rom) and lo)
17  BUF_H_N    = not ((ram or rom) and hi)
16  TO_RAM     = w
~~~

U10 and U13 face the bus on their A sides. Direction high sends data to local chips. SRAM and EEPROM OE_N use RD_N, and the EEPROM write pins stay at +5 V. IOSEL0_N never selects the shared memory directly. Verify timing against the populated [address mux](https://assets.nexperia.com/documents/data-sheet/74HC_HCT157.pdf) and [transceiver](https://www.ti.com/lit/ds/symlink/sn74hct245.pdf). Verify the 68000 adapter concept against the [68000 bus cycles](https://www.nxp.com/docs/en/reference-manual/MC68000UM.pdf) before assigning processor-side pins.
