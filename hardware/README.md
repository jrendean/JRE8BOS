# Hardware

Open the project files in KiCad 10.0.9. Both revised single-board computers are routed engineering prototypes. [Standalone prototype packages and order checks](output/fabrication/Prototype-order.md). The engineering review below still applies to production.

| Project | Footprints | DRC findings | Unrouted | Schematic differences | ERC errors | ERC grid warnings |
|---|---:|---:|---:|---:|---:|---:|
| [6502](sbc/6502/6502.kicad_pro) | 126 | 0 | 0 | 0 | 0 | 295 |
| [Z80](sbc/Z80/Z80.kicad_pro) | 126 | 0 | 0 | 0 | 0 | 279 |

Each project includes its hierarchical schematic, PCB, local symbol and footprint libraries, and two review tables. [6502 parts](sbc/6502/assembly.csv) and [Z80 parts](sbc/Z80/assembly.csv) match the schematic values and assigned footprints against the actual boards. Source names such as CPU, ADDR_GLUE and MEM_GLUE map to U10, U15 and U16. The seven-contact controller ports leave pads 5 and 6 unused. Review imported order codes before procurement. Check the CPU orientation, PLCC socket, coin holder, audio jack switch contacts, regulator tab, trimmer, controller connectors and cable orientation against physical parts. Check sockets and plugs on the first article.

The raw KiCad translations are under [reference](reference/). The original EasyEDA Pro archive is [ProPrj_JRE8BOS_2026-12-26.epro](ProPrj_JRE8BOS_2026-12-26.epro). Reimport into a separate directory. The historical Z80 copper is preserved there. The KiCad translation of that copper reported clearance and shorting issues. Compare with the original EasyEDA checks and the built board before treating those as defects in the working revision.

For fabrication review, see the [standalone power and timing analysis](sbc/Power-and-timing.md) and [full-scale module fit guide](output/pdf/VERA-X-fit.pdf).

## Assembly

**Use the [timing and interrupt assembly guide](sbc/Bus-options.md) for JP101-JP106 and TP101-TP107.** The 10 MHz defaults use the existing Git GAL and MMU. Fit pull-up R110 on both boards and R111 on Z80. The footprint totals include eight mounting holes and all etched pads on each board.

The assembly tables use FTDI power for both reset variants. Fit J24 across 2-3 with power off. Omit J1 and U20 for this build. For barrel power, fit both, check the edge heatsink clearance and use J24 across 1-2. The Value column follows KiCad. Review records reported device differences.

| Option | Populate | Leave open or omit |
|---|---|---|
| Through-hole reset, default | U22 DS1813, close JP90 | U90 and C90 |
| Manual reset supervisor | U90 MCP1319MT-46LE/OT and C90 100 nF | U22 and JP90 |

SW1 and J27 operate the selected reset circuit. U90 uses pin 1 for active-low reset, pin 4 for manual reset and leaves pin 3 open. Check the selected trip voltage and release timing at the CPU under slow supply ramps and repeated button presses. Fit one oscillator per position. Y1 is 10 MHz XO and Y2 is 1.8432 MHz XO. The two can sizes share ground and output. Use a 5 V module with an unused pin 1 or an enable input that defaults on. Both existing machines run at 10 MHz. The revisions retain this target. Check the fitted CPU and memory timing before running at full speed.

The [firmware wiring notes](../docs/DEVELOPMENT.md#rtc-and-i2c) use U12 PB0 / PB1 through U2 SN74LS07N to pull SCL / SDA low. PC3 / PC2 sense the lines. J28 pins 1 to 4 carry +5 V, ground, SDA and SCL. R10 plus R7 (6502) or R107 (Z80) provide 4.7 k ohm pull-ups. U1 is MCP7940N-I/P. C14 on the X1 input of U1 is 10 pF and C13 on its X2 input is 8.2 pF. Check the installed crystal load, startup, backup current and drift. Keep the RTC multifunction output available via its pull-up. Verify the cell holder polarity before fitting the battery.

J23 carries VERA stereo into the line buffers. Pin 25 feeds left and pin 26 feeds right. On both boards CN1 pin 1 is ground, pin 2 is right and pin 3 is left. Pads 4 and 5 are isolated. Verify the jack with a plug inserted before fitting. RP1 is accepted. See the [standalone audio, RTC and bus checks](sbc/Bring-up.md) for the pin legends and test sequence.

## Mechanical mounting

Both boards use the same pattern. Dimensions are millimetres from the top-left corner of the board viewed from the component side. Positive X runs right and positive Y runs down. For absolute KiCad positions add (60, 20). The 170 x 170 mm outline and connector anchors are unchanged.

| Hole | Purpose | X | Y | NPTH diameter |
|---|---|---:|---:|---:|
| H1 | Upper left | 5 | 5 | 3.0 |
| H2 | Upper right | 165 | 5 | 3.0 |
| H3 | Lower right | 165 | 165 | 3.0 |
| H4 | Lower left | 5 | 165 | 3.0 |
| H5 | VERA left, upper | 75.596 | 32.475 | 3.2 |
| H6 | VERA right, upper | 165.096 | 22.475 | 3.2 |
| H7 | VERA left, lower | 75.596 | 53.975 | 3.2 |
| H8 | VERA right, lower | 165.096 | 53.975 | 3.2 |

[The 6502 layout](sbc/6502/6502.kicad_pcb) and [the Z80 layout](sbc/Z80/Z80.kicad_pcb) both use four layers. Inner layer 1 is dedicated to ground. Both boards use some inner layer 2 space for signals alongside the +5 V pour.

H1 to H4 reproduce the four original circular EasyEDA cutouts. The VERA holes use the host PCB diameter from [OtterX Vega EV1](https://github.com/RetroRemake/OtterX/blob/main/Vega_EV1/OtterX.kicad_pcb). The [VERA rev4 PCB](https://github.com/jburks/vera-module/blob/rev4-clean/pcb/rev4/vera-module-rev4.kicad_pcb) has 4 mm drills despite its 3.2 mm footprint names. Both establish the same 89.5 mm horizontal spacing and asymmetric 21.5 mm and 31.5 mm vertical spacings.

Use J23 pin 3 (+5 V) as the common datum. On the module that is pin 1 at (159.96, 133). On OtterX that is pin 3 at (104.46, 65.75). On both SBCs it is pin 3 at (190.556, 73.975). The four offsets are (-54.96, -21.5), (34.54, -31.5), (-54.96, 0) and (34.54, 0). The original EasyEDA hole pattern was 90 mm wide. To align it with the headers the left holes moved 0.404 mm left and the right holes 0.904 mm left. The two lower holes moved down 1.270 mm. H5 moved down 0.217 mm and H6 moved up 0.258 mm. Align the 24-pin module to J23 pins 3 through 26. Pins 1 and 2 are unused on these SBCs.

KiCad stores H1 to H8 as locked, board-only mechanical footprints with a 7 mm diameter exclusion for zones, tracks and vias. The project libraries contain both drill sizes. Separate metric NPTH exports confirmed all eight positions per board. Use the 3 mm nominal corner drill when checking fastener fit. Verify screw heads and spacers against the jack and keyboard housing, and dry-fit the module over the CPU socket, oscillator, input connectors and their cables. The module and host PCB data establish XY alignment. The owner confirms the installed VERA X connector and standoffs set the intended height.

## Layout and release review

Both outlines measure 170 x 170 mm. The 6502 retains the external connector positions. The stack is front signals, GND, +5 V with signal tracks, rear signals. Each filled internal zone formed one connected region. The nominal net clearance is 0.16 mm. The project minimum trace width is 0.1524 mm. Confirm actual fabrication limits and stack with the board house.

| Board | Default clock total including branches (mm) | FTDI feed (mm) | Tracks on +5 V layer (mm) | Vias |
|---|---:|---:|---:|---:|
| 6502 | 166.1 | 182.4 | 782.0 | 483 |
| Z80 | 130.2 | 175.4 | 334.1 | 580 |

- Review the longer clock branches and return paths on the bottom layer. Signal traces cut into the +5 V reference. Inspect plane necks at DIP rows and connectors. Scope clock edges at the CPU, decoder and far loads, then check the RTC crystal area for coupled noise. Keep four layers. Favor the front face for fast edges over GND and review any remaining crossings of +5 V voids on the rear face.
- The original DC jack, 7805, FTDI source selector and switch remain. Check the 0.33 mm FTDI feed and regulator path at measured peak load. Verify the source limits, drop to the farthest IC, regulator dissipation, heatsink clearance and power-off behavior with USB attached. Size any larger redesign from those results.
- The revised schematics tie unused inverter inputs low, UART CTS and DSR high and Z80 NMI high. Check serial software that expects asserted modem status. The unused Z80 decoder pins 10 and 11 require a device-specific bias review. Verify the exact GAL, CPLD, logic families, clock enable behavior and CPU speed grades. Check memory access time plus decode delay at the selected clock.
- [6502 PLD pins](sbc/6502/pld-pins.csv) and [Z80 PLD pins](sbc/Z80/pld-pins.csv) map the active image and isolated options. Five U16 bank outputs end at the socket. Two more, pins 27 and 28, reach open timing links. Keep these links isolated when using the repository image.
- Compare component bodies, mating plugs and polarity on a physical print. Imported footprints have incomplete courtyards. The stock missing-courtyard and footprint-type checks are ignored by the project rules. Both boards have reference markings on the fabrication layer. Use the assembly tables for crowded areas.
- Run a current-limited bring-up with the logic socketed. Check rail voltage, reset and both clocks first. Test ROM boot, all RAM banks, UART, LCD, input adapter, VERA, RTC retention and stereo output on each CPU. Record measured results before ordering a batch.

The .erc and .drc files are KiCad JSON snapshots. The remaining schematic warnings are imported endpoints off grid. Use the existing endpoints when editing, then rerun ERC. For the PCB, refill zones and run DRC with schematic parity enabled. The checks cover connectivity and project design rules. Power integrity, timing, physical fit and operation still need independent validation.

## Modular work

Open the [Rev A system overview](modular/rev-a/README.md) for the six-slot backplane, 6502 and Z80 processor cards, shared memory, console and VERA/audio cards. See the [connector comparison](modular/bus.csv) for differences from the recovered artwork.

[Additional CPU drafts](modular/drafts/README.md) cover the 6809, 8088, 8086 and 68000. The [fabrication review](RELEASE.md) distinguishes the standalone computers and plug-in projects.

## Component references

Check the reset package orientation and ordering option against the [Analog Devices supervisor drawing](https://www.analog.com/media/en/technical-documentation/data-sheets/DS1813.pdf) and [Microchip pin table](https://ww1.microchip.com/downloads/en/DeviceDoc/21985D.pdf#page=23). The [Z80 CPU manual](https://www.zilog.com/docs/z80/z80cpu_um.pdf) describes the edge-sensitive NMI input. Check [return-current guidance](https://www.ti.com/lit/an/scaa082a/scaa082a.pdf) during plane review.
