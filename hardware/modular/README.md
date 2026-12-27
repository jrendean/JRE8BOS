# Modular computer

**Start with [Rev A](rev-a/README.md).** The six-slot backplane, two interchangeable CPU cards and one shared RAM/ROM card are in [rev-a](rev-a/). The [memory population table](rev-a/memory/population.csv) gives both builds. The [logic notes](rev-a/decode.md) specify the new PLD behavior. Install one CPU at a time.

The connector-only [bus draft](bus-draft/bus-draft.kicad_pro) records the ground change. The three recovered projects below retain the older contact assignment for comparison. Use Rev A when laying out additional cards.

The [system design](../../docs/wiring/MODULAR_BACKPLANE_SYSTEM.md) specifies DIN 41612, 5 V distribution and space for 24 address lines and 16 data lines. The recovered six-slot schematic says five slots in a note. The actual schematic and layout contain six. The [contact audit](bus.csv) compares all six connectors against the CPU and memory drafts. The recovered designs mark B3 through B19, B30 and B31 NC. The six-slot bus draft connects all 19 to ground. Keep those contacts as parallel return paths on new cards and on the backplane. Tie each to the adjacent ground plane with a short connection. Keep an unbroken ground layer below the front signal layer and avoid taking bus lines across voids in the rear reference plane. Check far-end ringing with a fully populated backplane before choosing termination values. Verify older mating cards before inserting them.

## More CPU cards

See the [new CPU studies](drafts/README.md) for the 6809, 8088, 8086 and 68000. These cards use the Rev A connector and common byte/word memory. Only one CPU may be installed at once.

## Recommended card split

| Location | Circuit | Boundary |
|---|---|---|
| Backplane | 5 V entry, switching, rail supervision, reset button and header, local bulk and slot bypass | One reset source per system. Reuse the selectable through-hole and manual-reset population options. Each CPU card adapts RESET_N to its own timing. |
| Slot 1, one CPU installed | W65C02 or Z80, two-size clock module, CPU-specific GAL, bank registers and address mapper, bus drivers, interrupt adapter | Translate native cycles into qualified requests, byte selects and reads/writes. Keep the 6502 phase timing and Z80 refresh/acknowledge handling local. |
| Slot 2, shared memory | SRAM, boot ROM or flash, data buffers and physical enable logic | Accept translated addresses. Suppress ROM during shadowing and prevent simultaneous data drivers. The CPU translates ROM reads into a physical boot aperture. |
| Slot 3, console and utility | 16550 and dual-size clock, both PPIs, LCD, input adapter and RTC | Keep the RTC with PB0/PB1 and PC3/PC2. This keeps I2C wiring on one card. Check battery replacement access with adjacent cards installed. |
| Slot 4, video and sound | VERA, stereo buffer, reference divider and output jack | Keep the analog path on the video card. Use a separate line-return path into the local ground plane and keep the analog section clear of digital clock fanout. |
| Slots 5 and 6 | Expansion or future storage | Reserve until timing, card pitch and power budget are measured. |

Use IOSEL0 for bank control, IOSEL1 for the UART, IOSEL2 for GPIO and IOSEL3 for VERA. Both processor cards present the low byte, reserve the high byte and take IRQ0_N plus NMI_N. The power feed and reset source are on the backplane. Leave the other interrupt request lines separate until a priority adapter is fitted.

## Recovered projects

The three earlier native projects came from Git revision f2348e1. They include project-local libraries reconstructed from their saved symbols and PCB geometry. These files preserve the recovered circuits for comparison. The [EasyEDA backplane](../reference/original-Backplane/Backplane.kicad_pro) is another earlier design.

| Project | Outstanding issues |
|---|---|
| [Backplane](backplane/backplane.kicad_pro) | Four open connections on A19, A20, IOSEL1_N and RD_N. Six stray wire ends in the schematic. Power, bypass and reset remain design notes. |
| [Z80 CPU](z80-cpu-card/z80-cpu-card.kicad_pro) | Oscillator X1 has three pad/net conflicts. IOSEL4_N is open. Four silkscreen edge violations. Replace X1 with the dual-size clock pattern when rebuilding. |
| [Memory](memory-card/memory-card.kicad_pro) | ROMB0 is open. An A6 via violates copper-to-edge clearance. PWR1 lacks a board footprint. ERC also reports six undriven pins and 46 warnings. Resolve the bank ownership decision before reusing the two GALs. |

## Decisions before release

1. Use the grounded row B assignment. Confirm six slots. Verify the actual DIN connector pair, keying, card outline, front-panel location, maximum height, support and slot pitch with a mechanical mock-up.
2. The CPU owns the mapper. The memory card owns physical chip selects. Confirm the boot aperture, the $4000 bank window and full RAM mode on both processors.
3. Freeze the first 8-bit cycle truth table, clock ownership, READY behavior, interrupt priority, slot loads and reset release timing. Simulate 6502 read/write qualification and Z80 interrupt acknowledge and refresh cycles before layout.
4. Build up a single CPU, memory and console first. Add video after both CPU cards can boot, switch banks and access the RTC.
