# CPU studies for the six-slot backplane

Install only one master card. All projects use the Rev A DIN connector datum and four-layer stack. Open each KiCad project with its own local libraries. These are separate designs from the fixed-cycle 6502 and Z80 cards. Existing SBC and module decoder images are incompatible with the draft controllers.

| Host | Memory | KiCad state | Remaining PCB connections |
|---|---|---|---:|
| [MC68B09P](cpu-6809/cpu-6809.kicad_pro) | Byte | Routed draft | 0 |
| [8088](cpu-8088/cpu-8088.kicad_pro) | Byte | Schematic and component placement | 118 |
| [8086](cpu-8086/cpu-8086.kicad_pro) | Word | Schematic and component placement | 139 |
| [MC68000P](cpu-68000/cpu-68000.kicad_pro) | Word | Schematic and component placement | 162 |

Each schematic passed KiCad ERC, each PCB matched its schematic and no clearance, outline or courtyard violations were reported. The three unrouted boards have open connections as shown. Symbol pins are passive for assigning the connections. The checks cannot establish electrical compatibility or cycle correctness. All PLD names identify design roles. The truth tables below are bring-up targets and still need device fitting, logic simulation and hardware review.

## 6809

U1 uses the internal-clock MC68B09P pinout. Use a 5 V can at Y1. Start at 4 MHz into EXTAL for a nominal 1 MHz E cycle. A qualified 8 MHz source targets 2 MHz after verifying the timing margin. Keep XTAL grounded for this oscillator arrangement. Do not substitute a 6809E. MRDY, DMA request and HALT are locally biased. J3 exposes E, Q, BA, BS and ground. Check the board's reset and interrupt levels before enabling a peripheral.

U2 uses E at pin 1 and R/W at pin 2. Decode the FE page from CA15..CA8. Gate data direction with the CPU R/W signal and assert memory and I/O strobes during E only. Treat the address as invalid during bus relinquish and check dummy-cycle behavior. The pull-ups prevent external DMA selection. No dynamic READY or arbitration is implemented. U4 uses the bank latch inputs and programming connector of the Rev A 8-bit design. Keep $4000 through $7FFF available as the banked aperture. Both reset-vector reads at $FFFE and $FFFF must hit the last two bytes of the 32 KiB low ROM.

| Address | Function |
|---|---|
| $FE00?$FE1F | IOSEL0_N, bank control and ROM-off latch |
| $FE20?$FE3F | IOSEL1_N, UART |
| $FE40?$FE5F | IOSEL2_N, PPI group |
| $FE60?$FE7F | IOSEL3_N, VERA |
| $FE80?$FEFF | Unassigned expansion windows |
| $FF00?$FFFF | ROM vectors until overlay release |

The design follows the [6809 bring-up notes](../../../docs/wiring/6809_BREADBOARD_BRINGUP.md). Run the vector loop before installing an interrupt source. Confirm the clock source, clock ratio, interrupt pulls and XTAL termination against the exact ordered part. Verify overlay release from RAM and check byte order in the firmware.

## 8088 and 8086

The minimum-mode clock and reset follow the [x86 wiring plan](../../../docs/wiring/8088_8086_BREADBOARD_BRINGUP.md). Y1 supplies 15 MHz EFI. U2 generates the nominal 5 MHz processor clock and synchronizes READY. Verify oscillator enable and the two AEN/RDY paths. CPU reset is the positive output of U2. Do not feed active-low RESET_N directly to CPU pin 21. Keep the clock running throughout waits.

U3, U4 and U5 present stable low, middle and high addresses to the slot. The 8088 buffers the middle address directly. The 8086 latches that byte and BHE_N because they become data and status. U6 handles the low byte on both cards. The 8086 also fits U7. The two U8 programs must differ because CPU pin 28 uses opposite memory/I/O polarity. INTACK_N, read and write qualification and data-driver disable during float must be checked against the real processor. Start with memory-only test cycles, polled I/O and a conservative bus load.

| Card | SRAM target | CPU boot space | CPU-to-bus translation |
|---|---|---|---|
| 8088 | 00000 through 7FFFF | F8000 through FFFFF | Translate CPU address to F80000 OR (address AND 7FFF). Use D0 through D7, BE0_N low and BE1_N high. |
| 8086 | 00000 through 7FFFF | F0000 through FFFFF | Translate CPU address to FF0000 OR (address AND FFFF). Derive BE0_N from latched A0 and BE1_N from latched BHE_N. |

On 8088 check the physical top bits against U5 and U9. XA19 feeds A19, so the ROM prefix drives only A23..A20. U8 must drive A18..A16 low in that window. A15 is high in the upper 32 KiB and the low EEPROM ignores it. On 8086 U8 drives A16 through A18 high in the ROM aperture. Split the wide image by byte parity. Confirm physical reset address FFFF0, the first far jump and the desired I/O block spacing. Upper-byte transfers to byte-only devices, programmable waits, vectored interrupts and actual PLD fitting are outstanding.

## 68000

The [68000 notes](../../../docs/wiring/68000_BREADBOARD_BRINGUP.md) describe independent open-collector sinks for HALT and RESET. The backplane supplies only RESET_N. U2 makes a local active-high drive and Q1 and Q2 keep the CPU pins electrically separate. Check the E/B/C order before assembly. IRQ0_N is the initial single interrupt level. Complete the acknowledge and timeout logic before enabling interrupts.

U3 and U4 buffer address lines A1 to A15. U7 handles the upper address translation. U8 must implement the asynchronous cycle controller. Use A1..A19 for word addressing on the wide card. U5 maps CPU D15..D8 and the upper strobe to the even bus lane D7..D0 and BE0_N. U6 maps CPU D7..D0 and the lower strobe to the odd lane D15..D8 and BE1_N. U9 gives an odd I/O address a path to the low 8-bit peripheral bus. Its output enable and the two RAM/ROM paths must be mutually exclusive.

Map CPU 000000..00FFFF to FF0000..FFFFFF for reset and CPU 100000..1FFFFF to 000000..0FFFFF for SRAM. Program the even ROM with the high byte of each CPU word. Verify initial stack and program-counter vectors at 0 and 4. Keep the low-byte peripherals at odd addresses until the firmware and console team confirm the register stride. Resolve the access timeout, DTACK and BERR source, CPU-space response, autovector policy, interrupt priority, boot overlay and speed before routing. Check the actual 64-pin socket against the 22.86 mm row spacing.

## Reference checks

Check the minimum-mode CPU variants and latch inputs against [Intel's family manual](https://www.ceibo.com/eng/datasheets/Intel_8086_Family_Users_Manual.pdf#page=154), the [80C88 signal table](https://www.renesas.com/en/document/dst/80c88-datasheet#page=6), [80C86 pins](https://www.renesas.com/en/document/dst/80c86-datasheet#page=4) and the [clock generator](https://www.renesas.com/en/document/dst/82c84a-datasheet). Check the Motorola strobes and asynchronous termination against the [M68000 user manual](https://www.nxp.com/docs/en/reference-manual/MC68000UM.pdf). Keep per-CPU decode and timing local. The [mating connector table](../rev-a/pinout.csv) is the established 96-contact assignment.
