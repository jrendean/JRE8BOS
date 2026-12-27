# Six-slot modular system / Rev A

Open one of these KiCad 10 projects. Install one processor card at a time. Both use the same memory card. Earlier projects in the modular directory retain their original connector wiring.

| Project | Function | Routing status |
|---|---|---|
| [Backplane](backplane/backplane.kicad_pro) | Six identical 96-pin sockets, regulated 5 V distribution and common reset | Routed, 0 opens |
| [6502](cpu-6502/cpu-6502.kicad_pro) | W65C02S, CPU-local bank mapper and 6502 cycle translator | Routed, 0 opens |
| [Z80](cpu-z80/cpu-z80.kicad_pro) | Z80, CPU-local bank mapper and Z80 cycle translator | Routed, 0 opens |
| [Memory](memory/memory.kicad_pro) | Shared byte or word SRAM and boot EEPROM | Routed, 0 opens |

**Engineering prototype.** All four Rev A boards are routed. Review connector fit, complete the programmable logic and timing work and confirm supply capacity before ordering. The memory PCB supports either population with the same routed copper.

The [mating connector table](pinout.csv) lists all 96 pins, including intentional NCs. Park any older DIN cards until their contact assignments are checked. The CPU card and memory card use a common four-layer stack, but the current routing remains a prototype.

## Shared memory assembly

| Build | Fit | Jumper | CPU-side interface | Capacity |
|---|---|---|---|---|
| Byte | U1 through U10 and common passives | JP1 open | 6502, Z80 and 6809 and 8088 drafts | 512 KiB SRAM, 32 KiB EEPROM |
| Word | Byte build plus U11 through U13 and C12 through C14 | JP1 closed | 8086 and 68000 drafts | 1 MiB SRAM, 64 KiB EEPROM |

Use the [population list](memory/population.csv) to select parts. The base build keeps both PLDs, all address multiplexers and the low-byte transceiver. R1 pulls WIDE low by default. Fit the upper memory and buffer before closing JP1. Change width only with power off. Both processors in this revision require the byte build or a fully populated board with JP1 open.

D0 through D7 carry the even byte on wide cards. D8 through D15 carry the odd byte. Both byte enables are active low. In byte mode, BE0_N selects D0 through D7 for every address. High data pins remain available for future cards. Word mode drops A0 at the memory devices and selects A1 through A19. Both enables are inactive during an idle cycle.

| Transfer | BE0_N | BE1_N | SRAM or EEPROM chip address |
|---|---:|---:|---|
| Compact byte, either parity | 0 | 1 | A18..A0, EEPROM uses A14..A0 |
| Wide even byte | 0 | 1 | A19..A1, EEPROM uses A15..A1 |
| Wide odd byte | 1 | 0 | Same word address as its preceding even byte |
| Wide aligned word | 0 | 0 | Both chips at that word address |

The [8088 has an eight-bit external bus](https://www.ceibo.com/eng/datasheets/Intel_8086_Family_Users_Manual.pdf#page=154). A future 8088 card needs address latches and boot translation. An 8086 adapter must derive byte enables from A0 and BHE_N and split misaligned words. A 68000 adapter should send its upper, even byte to D0 through D7 and its lower, odd byte to D8 through D15. It must translate strobes, map the initial vectors and generate DTACK. Build separate EEPROM images from even and odd bytes for the two lanes. CPU cards for these later processors and 6809 are future work.

## CPU and bank mapping

U2 qualifies cycles. U3 expands each 32-byte I/O window into IOSEL0_N through IOSEL7_N. U4 uses the [existing bank-register logic](../../../src/firmware/MMU/Common/JRE8MMU.PLD) with the processor-specific signals wired to the existing pin assignments. The original and proposed connector assignments appear in the [contact audit](../bus.csv). The processor maps the address before driving the bus. The shared card has no processor-specific boot latch.

- A control write targets IOSEL0_N. D0 disables boot ROM until reset. D1 through D5 choose one of 32 RAM pages. D6 enables the 16 KiB window at $4000 through $7FFF. A bank selection replaces the upper five physical SRAM address bits while that window is active.
- Boot ROM is selected for $8000 through $FFFF on 6502 except the $FE00 I/O page. Z80 boots from $0000 through $7FFF. The host drives A23..A19 high for boot reads and low for other cycles. U4 forwards the original lower 16 address bits outside the bank window. The same EEPROM serves both host layouts with a processor-specific image. Check vectors before swapping the processor.
- The 6502 uses $FE00, $FE20, $FE40 and $FE60 for the mapper, UART, GPIO and VERA. Z80 uses ports $00, $20, $40 and $60. Each allocation is 32 bytes. No console card is included here.
- The installed CPU is the only bus master. The CPU card reads IRQ0_N and NMI_N. The reserved interrupt pins need a future priority adapter. Populate the low-byte straps and leave the high byte inactive. Use only one 5 V oscillator can per Y1. Verify pin 1 permits open operation. Choose the oscillator after a worst-case cycle calculation for the actual CPU, RAM, ROM and logic. The first cards use fixed cycles. READY_N, expansion DMA and interrupt prioritization still require CPU-side adaptation.

## Backplane and power

Six parallel slots use the same pinout. The slot pitch is 32 mm. The board is 219 x 136 mm with four 3.2 mm mounting holes. Cards use a 159.8 x 100 mm outline aligned to the right-angle connector board-edge mark. Confirm the DIN connector family, guide rails, mechanical fasteners, card clearance and insertion direction with actual parts.

B3 through B19, B30 and B31 are grounded on the backplane and all new mating cards. Each slot has 27 ground contacts and three +5 V contacts. The six Rev A sockets passed a 576-contact comparison against the proposed pinout. Check foreign cards before insertion. The two inner layers are dedicated to ground and +5 V on the backplane. Use J1 for the selected CPU, J2 for memory and J3 for a future console. Keep the slot order fixed during timing tests.

J7 takes **regulated 5 V**. F1 is a series fuse. J8 accepts the external power switch. Size F1, switch, wiring and connector after measuring load and startup current. SW1 and J9 share the manual reset input. Fit only one population.

| Reset build | Fit | Omit |
|---|---|---|
| Through-hole default | U22 DS1813 and a closed JP90 | U90 and C90 |
| SMD with manual reset | U90 MCP1319MT-46LE/OT and C90 | U22 and JP90 |

Validate the reset pulse at the most distant card. Check local software reset behavior, power cycles, current limits, fuse choice, initial current draw and the far-slot 5 V rail before fitting peripherals.

## Four-layer power and routing review

The backplane, both first CPU cards and memory use outer-layer signals, In1 ground and In2 +5 V. A fresh zone refill found one filled area on each inner layer of every board. No signal tracks occupy either inner layer. The long +5 V straps on the original memory and CPU layouts were removed. Every populated rail input is accessible through a plated pad or a local via. The high byte chips can be omitted without relying on their sockets to carry power or a common ground.

The backplane retains its 5 V input, F1 and external switch connection. The VIN5 and fused feed were widened from 1.85 to 2.60 mm. Local supply traces at U90 are 0.40 mm. Each slot now has a 100 nF bypass and 10 uF reservoir beside its power pins, with the nearest bypass supply pad about 8.25 mm from A2. Keep slot B grounds and all three +5 V contacts mated. Confirm enclosure clearance for the six radial capacitors before release.

On the CPU cards Y1 and the oscillator bypass moved next to the processor. R1 remains in series with the separate bus clock. Measured total local clock copper, including the path to the decoder, fell from about 91 to 46 mm on the 6502 and from 98 to 58 mm on the Z80. A full-length backplane clock is a separate timing load. Check the near and far edges with all slots loaded. A copper length is not a frequency rating.

| KiCad project | ERC findings | DRC violations | Opens | Schematic differences | GND areas | +5 V areas |
|---|---:|---:|---:|---:|---:|---:|
| Backplane | 0 | 0 | 0 | 0 | 1 | 1 |
| 6502 | 0 | 0 | 0 | 0 | 1 | 1 |
| Z80 | 0 | 0 | 0 | 0 | 1 | 1 |
| RAM/ROM | 0 | 0 | 0 | 0 | 1 | 1 |

Checks used KiCad CLI with a zone refill and schematic parity. An independent XML netlist check verified the connector and memory lane assignments. All four outlines, DIN anchors and schematic pin-to-net assignments match the starting layouts. These are connectivity checks. ERC uses custom passive pins and cannot validate drive direction. Check the actual part logic families, write timing, return current density, EEPROM access and supply limits under load. Reserve board-release sign-off until the mating geometry and decode behavior are reviewed.

The [decoder specification](decode.md) defines the missing programmable logic. The CPU-specific U2s and memory U1/U2 need new fitted designs. Existing SBC decoder images have different pins. The MMU needs a programming and timing test. No board has been fabricated or bench-tested.

For first power, verify supervisor and supply with empty slots. Exercise memory on a fixture with the CPU absent. Check all addresses, the byte strobes, EEPROM contents and high impedance during unselected and invalid cycles. Test the two CPU cards individually, then each reset vector, the I/O page, the ROM-off write and all 32 banks. Run both lane populations before introducing a wide CPU adapter.

### Review evidence

Each project includes its own symbol and footprint tables and a four-layer board. Open the project first. In KiCad, refill zones and run DRC with schematic parity enabled to reproduce the report. All 19 proposed additional return contacts matched at all six slots and on the three card designs. The byte-lane exercise checked 65,536 combinations of width, region address A23..A15, reset, memory request, strobes and lane enables. It verified the proposed decoder equations as a behavioral model only. PLD fitting, edge skew and board-level setup and hold are still open.

The 8-bit module targets an initial bench system with a single CPU, one memory card and a console card. The slot proposal keeps UART, PPI and battery-backed RTC together. VERA and its analog stage share the video card. See the [other card assignments](../README.md).

## Additional processors

[Processor studies](../drafts/README.md) includes the 6809 card and the 8088, 8086 and 68000 interface placements. Use the current bus and RAM/ROM mode table. PLD development, a socket check and timing review are required before integrating another host.
