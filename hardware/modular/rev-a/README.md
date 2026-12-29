# Six-slot modular system / Rev A

Open one of these KiCad 10 projects. Install one processor card at a time. Both use the same memory card. Use the [project index](../README.md) to locate each card.

| Project | Function | Routing status |
|---|---|---|
| [Backplane](backplane/backplane.kicad_pro) | Six identical 96-pin sockets, barrel jack, 7805, selectable 5 V distribution and common reset | Routed, 0 opens |
| [6502](cpu-6502/cpu-6502.kicad_pro) | W65C02S, CPU-local bank mapper and 6502 cycle translator | Routed, 0 opens |
| [Z80](cpu-z80/cpu-z80.kicad_pro) | Z80, CPU-local bank mapper and Z80 cycle translator | Routed, 0 opens |
| [Memory](memory/memory.kicad_pro) | Shared byte or word SRAM and boot EEPROM | Routed, 0 opens |
| [Console](console/console.kicad_pro) | UART, two PPIs, LCD, inputs and battery-backed RTC | Routed, 0 opens |
| [Video](video/video.kicad_pro) | VERA X, stereo buffer and line output | Routed, 0 opens |

**Engineering prototype.** All six Rev A boards are routed. Review connector fit, verify the programmed logic and measured timing and confirm supply capacity before ordering. The memory PCB supports either population with the same routed copper. See the [SBC part grades and timing limits](decode.md#sbc-parts-and-the-10-mhz-prototype) before ordering the CPU and memory cards.

The [mating connector table](pinout.csv) lists all 96 pins, including intentional NCs. Park any older DIN cards until their contact assignments are checked. Each card uses a four-layer stack. See the [I/O assembly and serial test](io.md).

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

U2 qualifies cycles. U3 expands each 32-byte I/O window into IOSEL0_N through IOSEL7_N. U4 combines [bank mapping and wait states](logic/README.md). The original and proposed connector assignments appear in the [contact audit](../bus.csv). The processor maps the address before driving the bus. The shared card has no processor-specific boot latch.

- A control write targets IOSEL0_N. D0 disables boot ROM until reset. D1 through D5 choose one of 32 RAM pages. D6 enables the 16 KiB window at $4000 through $7FFF. A bank selection replaces the upper five physical SRAM address bits while that window is active.
- Boot ROM is selected for $8000 through $FFFF on 6502 except the $FE00 I/O page. Z80 boots from $0000 through $7FFF. The host drives A23..A19 high for boot reads and low for other cycles. U4 forwards the original lower 16 address bits outside the bank window. The same EEPROM serves both host layouts with a processor-specific image. Check vectors before swapping the processor.
- The 6502 uses $FE00, $FE20, $FE40 and $FE60 for the mapper, UART, GPIO and VERA. Z80 uses ports $00, $20, $40 and $60. Each allocation is 32 bytes. The console decodes both PPIs with A4. See [how the SBC map is reused](decode.md).
- The installed CPU is the only bus master. The CPU card reads IRQ0_N and NMI_N. The reserved interrupt pins need a future priority adapter. Populate the low-byte straps and leave the high byte inactive. Use only one 5 V oscillator can per Y1. Verify pin 1 permits open operation. Fit the 10 MHz oscillator. U4 stretches individual W65C02S transfers according to RAM, ROM and I/O selection or inserts WAIT cycles on the Z80. See the [10 MHz profiles](logic/README.md). Both cards sample READY_N on C25 for extra delays. Expansion DMA and interrupt prioritization remain future work.

## Connector locations

[Installed system](assembled.png) shows slots J1 through J4 populated and J5 and J6 available. The [backplane plan](slot-plan.png) shows the switch and reset positions. The [console and video comparison](slot-fit.png) shows the edge connectors from the component side.

The rear is the regulator edge. DIN A1 sits toward the rear of each slot. Look at a card from the component side with its DIN plug at the bottom. In this view the right edge faces the rear and the left edge faces the front. For that view in KiCad, rotate the screen 90 degrees clockwise. The backplane drawing is 1:1 in the PCB editor. The PNGs are scaled mechanical views. Use the KiCad footprints and measured parts for panel cuts.

| Location | Connections | Footprint view |
|---|---|---|
| Backplane | J30 faces rearward. J7 accepts regulated 5 V. SW2 is on the rear strip between J30 and the reset circuit. SW1 and J9 are for reset. | [Backplane](backplane/slot-fit.png) |
| CPU / J1 | JTAG J2 on the component side. One processor installed. | [6502](cpu-6502/slot-fit.png) or [Z80](cpu-z80/slot-fit.png) |
| Memory / J2 | JP1 selects width internally. | [Memory](memory/slot-fit.png) |
| Console / J3 | SNES 2, SNES 1, mouse and keyboard face the rear. FTDI faces up. The six PPI headers face the front. The LCD header takes a ribbon cable at the top. | [Console](console/slot-fit.png) |
| Video / J4 | VERA ports and CN1 audio face rearward. IRQ jumper JP1 is internal. | [Video](video/slot-fit.png) |
| J5 and J6 | Spare slots. | |

The [6809](../drafts/cpu-6809/slot-fit.png), [8088](../drafts/cpu-8088/slot-fit.png), [8086](../drafts/cpu-8086/slot-fit.png) and [68000](../drafts/cpu-68000/slot-fit.png) drawings show the draft placements. Their mechanical outlines use the same connector datum. Card heights, cable bends, the DIN mating depth and the enclosure openings need confirmation on physical parts.

### Which side faces the next slot?

In the [backplane plan](slot-plan.png) J1 is on the left and J6 on the right. The [installed view](assembled.png) looks from the other end, with J6 nearest the viewer. Use slot numbers to compare the drawings. The right-angle DIN plug and all other front-side parts project toward **higher slot numbers**. The video card at J4 presents its connector bodies to J5. The nearby face of J5 carries the solder joints. The console hardware at J3 similarly faces the solder side of J4.

The PCB contact assignments and the mating geometry agree. Viewed from above with the regulator at the rear, receptacle row A is left of row C. Columns 1 through 32 run rear to front. On the upright plug, row A is closest to the PCB edge. In KiCad's DIN 41612 type C male horizontal STEP, contact center heights from the component face are 1.41 mm for A, 3.95 for B and 6.49 for C. Mating to the vertical receptacle therefore puts the card component face 3.95 mm to the left of the slot centerline, with the parts extending to the right. A1 in each successive socket advances 32 mm. The offset cancels between cards.

### DIN connector fit and ordering

| Position | Part from the installed markings | Pitch and layout | Mounting centers |
|---|---|---|---|
| Backplane J1 to J6 | [Amphenol FCI 86093968124755V1LF](https://www.amphenol-cs.com/product/86093968124755v1lf.html) | Type C vertical female, 3 x 32, 2.54 mm | 90.00 mm |
| Plug-in cards J1 | [HARTING 09 03 196 6921](https://www.harting.com/en-US/p/DIN-Signal-C096MS-30C1-2-09031966921) | Type C right-angle male, 3 x 32, 2.54 mm | 88.90 mm |

Mounting distances above are measured on the PCBs. Each of the eleven connectors matches its KiCad 10 Type C footprint on all 96 contact holes (1.00 mm plated) and both fixing holes (2.85 mm unplated). The contact span is 78.74 mm. The five plug-in board edges coincide with the library edge datum 5.30 mm from row A. Compare the physical tails, mounting bosses and housing stop with [FCI C-8609-2028](https://cdn.amphenol-cs.com/media/wysiwyg/files/drawing/c-8609-2028.pdf) and the [HARTING drawing](https://www.farnell.com/datasheets/4078639.pdf) before freezing the drill set. The two end holes fasten each half to its own PCB.

**Backplane thickness:** Amphenol specifies a 1.60 mm minimum board and 2.50 mm tails. The KiCad stack is nominally 1.60 mm. [JLCPCB's standard tolerance](https://jlcpcb.com/capabilities/Capabilities?type=1) of +/-10% permits 1.44 to 1.76 mm. Obtain a finished thickness floor of 1.60 mm on the backplane or manufacturer confirmation that the thinner limit is acceptable for the chosen assembly. If changing thickness, check available tail projection and stackup first. This specific minimum applies to the vertical socket board.

### VERA height at J4

[Cross-section at 32 mm pitch](video/slot-clearance.png). With J5 empty there is no adjacent card in the module's direction. If J5 is filled, the two main 1.60 mm PCBs have 30.40 mm between facing surfaces. This is the space for the entire video stack above the **component face** of J4 plus anything protruding from the back of J5.

| Module body | Height above module | Source |
|---|---:|---|
| S-video mini-DIN | 12.80 mm | [MD-40S](https://github.com/jburks/vera-module/blob/rev4-clean/pcb/rev4/step/CUI_MD-40S.step) |
| VGA | 12.55 mm | [HD-15](https://github.com/jburks/vera-module/blob/rev4-clean/pcb/rev4/step/ICD15S13E4GV00LFc.stp) |
| Composite video | 12.00 mm | [RCJ-014](https://github.com/jburks/vera-module/blob/rev4-clean/pcb/rev4/step/CUI_RCJ-014.step) |
| SD socket | 3.40 mm | [SD](https://github.com/jburks/vera-module/blob/rev4-clean/pcb/rev4/step/c-2041021-3-b-3d.stp) |

These are nominal body heights calculated with the offsets and orientations in the [rev4 PCB](https://github.com/jburks/vera-module/blob/rev4-clean/pcb/rev4/vera-module-rev4.kicad_pcb). Other VERA X revisions, replacement parts, fitted cables and hardware can differ. A 2.54 mm pitch does not specify the mated height. For an example using KiCad's standard 8.5 mm female body and 2.54 mm pin spacer, the resulting gap between the carrier and VERA is 11.04 mm. The project uses a different imported socket footprint. Match the actual header and spacer on the assembled module.

With a 1.60 mm module and 3 mm reserved for a J5 solder tail aligned with the tallest jack, the nominal free space in mm is **13.00 minus the standoff length**. That leaves 1.96 mm at 11.04 mm, 1 mm at 12 mm, and zero margin at 13 mm. At 15 mm the two assumed envelopes overlap by 2 mm. A solder tail that falls outside the connector's footprint will not cause that overlap.

For a 2 mm installation margin, measure from the video card's component surface to its highest point with the module seated, all screws and nuts installed and the actual plugs inserted. Include CN1, capacitors, jumpers, program leads and the plug shells. Add the highest opposing solder tail or other protrusion from J5 at the same location. Keep that sum at or below **28.40 mm**. For a 3 mm tail, that means 25.40 mm on J4. Allow for card flex and insertion angle. If the populated system needs extra space, put video in the last slot or leave the slot on its component side empty. Recheck bus timing if changing slot order.

## Backplane and power

Six parallel slots use the same pinout. The slot pitch is 32 mm. The board is 219 x 136 mm with four 3.2 mm mounting holes. Cards use a 159.8 x 100 mm outline aligned to the right-angle connector board-edge mark. Confirm the DIN connector family, guide rails, mechanical fasteners, card clearance and insertion direction with actual parts.

B3 through B19, B30 and B31 are grounded on the backplane and all new mating cards. Each slot has 27 ground contacts and three +5 V contacts. The six Rev A sockets passed a 576-contact comparison against the proposed pinout. Check foreign cards before insertion. The two inner layers are dedicated to ground and +5 V on the backplane. Use J1 for the selected CPU, J2 for memory and J3 for the console and J4 for video. Keep the slot order fixed during timing tests.

### Power and reset

Fit **SW2**, the C&K 7101SYCQE maintained toggle, for onboard power. It sits 101.28 mm from the left and 8.70 mm from the rear edge, measured to the center terminal from the component side. It uses three 1.85 mm finished holes at 4.70 mm pitch. Check the [7000-series switch drawing, C termination](https://www.y-ic.jp/datasheet/fd/U11SYCQE.pdf#page=11) against the exact part. Fit the PC through-hole type. Confirm lug spacing, lever throw and contact continuity with the board unpowered.

SW2 closes 1 to 2 for ON. Terminal 3 is isolated. J8 is parallel to contacts 1 and 2. Leave J8 open with SW2 installed. For a remote panel switch, omit SW2 and wire a maintained switch to J8 instead. Closing either path powers the bus. The selector, input capacitors and 7805 can stay live with the bus off. Disconnect the input before servicing. Check contact current, fuse rating, wiring and inrush against the populated system. [Switch family ratings](https://www.ckswitches.com/media/2222/shortform.pdf#page=88).

SW1 and J9 both assert manual reset. J9 accepts a normally open momentary switch.

Power down before moving **one shunt on JP30**. Pin 2 feeds F1, then the selected power switch, then the +5 V plane. Disconnect the unused source.

| Source | Input | JP30 |
|---|---|---|
| Initial bench setup | J7 pin 1 regulated +5 V, pin 2 ground | 2-3 EXT |
| SBC-style linear supply | J30 center positive, 7.5-9 V DC into U20 | 1-2 REG |

Use a protected, current-limited supply. F1 is downstream of the regulator and selector. A short on the jack input needs source protection. U20 sits at the board edge for heatsink access. At 9 V in and 0.5 A out, the 7805 dissipates about 2 W before quiescent losses. Confirm dropout, transient load, ambient temperature, heatsink fit and the farthest slot voltage with the actual cards. The six slots share the regulator's current and thermal limits. The console cable carries serial signals and ground only.

Check the selected [7805 package and thermal data](https://www.ti.com/lit/ds/symlink/lm7800.pdf). Size F1, switch, wiring and connector after measuring load and startup current. SW1 and J9 share the manual reset input. Fit only one population.

| Reset build | Fit | Omit |
|---|---|---|
| Through-hole default | U22 DS1813 and a closed JP90 | U90 and C90 |
| SMD with manual reset | U90 MCP1319MT-46LE/OT and C90 | U22 and JP90 |

Validate the reset pulse at the most distant card. Check local software reset behavior, power cycles, current limits, fuse choice, initial current draw and the far-slot 5 V rail before fitting peripherals.

## Four-layer power and routing review

All six Rev A projects use outer-layer signals, In1 ground and In2 +5 V. A fresh zone refill found one filled area on each inner layer of every board. No signal tracks occupy either inner layer. The long +5 V straps on the original memory and CPU layouts were removed. Every populated rail input is accessible through a plated pad or a local via. The high byte chips can be omitted without relying on their sockets to carry power or a common ground.

The 7805 input has 100 uF and 330 nF, with 10 uF and 100 nF on the output. Each slot has a 100 nF bypass and 10 uF reservoir beside its power pins, with the nearest bypass supply pad about 8.25 mm from A2. Keep slot B grounds and all three +5 V contacts mated. Confirm enclosure clearance for the six radial capacitors before release.

R1 drives the separate 10 MHz bus clock. Track centerlines on the 6502 total 85.8 mm for MASTER_CLK and 72.1 mm for PHI2. Z80 CLK copper totals 108.1 mm including the branch to U4. Check oscillator edges and ringing at the CPU, U4 and far slot under load.

| KiCad project | ERC findings | DRC violations | Opens | Schematic differences | GND areas | +5 V areas |
|---|---:|---:|---:|---:|---:|---:|
| Backplane | 0 | 0 | 0 | 0 | 1 | 1 |
| 6502 | 0 | 0 | 0 | 0 | 1 | 1 |
| Z80 | 0 | 0 | 0 | 0 | 1 | 1 |
| RAM/ROM | 0 | 0 | 0 | 0 | 1 | 1 |
| Console | 0 | 0 | 0 | 0 | 1 | 1 |
| Video | 0 | 0 | 0 | 0 | 1 | 1 |

Checks used KiCad CLI with a zone refill and schematic parity. An independent XML netlist check verified the connector and memory lane assignments. The six connectors and five plug-in designs were checked against all 96 entries in the pinout. Each card uses 27 ground and three supply pins. These are connectivity checks. ERC uses custom passive pins and cannot validate drive direction. Check the actual part logic families, write timing, return current density, EEPROM access and supply limits under load. Reserve board-release sign-off until the mating geometry and decode behavior are reviewed.

Use the [programming pairs and wait-state tests](logic/README.md) with the [decoder specification](decode.md). Match U2 and U4 to each card. Bench verification and timing sign-off remain open.

For first power, verify supervisor and supply with empty slots. Exercise memory on a fixture with the CPU absent. Check all addresses, the byte strobes, EEPROM contents and high impedance during unselected and invalid cycles. Test the two CPU cards individually, then each reset vector, the I/O page, the ROM-off write and all 32 banks. Run both lane populations before introducing a wide CPU adapter.

### Review evidence

Each project includes its own symbol and footprint tables and a four-layer board. Open the project first. In KiCad, refill zones and run DRC with schematic parity enabled to reproduce the report. All 19 proposed additional return contacts matched at all six slots and on all five card designs. The byte-lane exercise checked 65,536 combinations of width, region address A23..A15, reset, memory request, strobes and lane enables. It verified the proposed decoder equations as a behavioral model only. The [fitted logic checks](logic/README.md) cover decode and wait behavior. Check edge skew and setup and hold on hardware.

The 8-bit configuration targets an initial bench system with a single CPU, one memory card and a console card. The console keeps UART, PPI and battery-backed RTC together. VERA and its analog stage share the video card. See the [other card assignments](../README.md).

## Additional processors

[Processor studies](../drafts/README.md) includes the 6809 card and the 8088, 8086 and 68000 interface placements. Use the current bus and RAM/ROM mode table. PLD development, a socket check and timing review are required before integrating another host.
