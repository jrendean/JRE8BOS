# Modular computer

**Use [Rev A](rev-a/README.md) for the six-slot system.** Open the project file in each board folder. Install one CPU at a time. The [memory population table](rev-a/memory/population.csv) covers byte and word builds.

| Hardware | KiCad project |
|---|---|
| Backplane | [backplane](rev-a/backplane/backplane.kicad_pro) |
| Slot 1 | [6502](rev-a/cpu-6502/cpu-6502.kicad_pro) or [Z80](rev-a/cpu-z80/cpu-z80.kicad_pro) |
| Slot 2 | [Shared RAM and ROM](rev-a/memory/memory.kicad_pro) |
| Slot 3 | [Serial console and peripherals](rev-a/console/console.kicad_pro) |
| Slot 4 | [VERA and stereo audio](rev-a/video/video.kicad_pro) |

Use the [Rev A contact table](rev-a/pinout.csv) for new cards. The [original contact comparison](bus.csv) records the changes from the recovered designs. Rev A connects B3-B19, B30 and B31 to ground. Verify these contacts on older cards before insertion. See the [system design](../../docs/wiring/MODULAR_BACKPLANE_SYSTEM.md) for the DIN 41612 bus concept.

## More CPU cards

See the [new CPU studies](drafts/README.md) for the 6809, 8088, 8086 and 68000. These cards use the Rev A connector and common byte/word memory. Only one CPU may be installed at once.

## Card assignments

| Location | Circuit | Boundary |
|---|---|---|
| Backplane | 5 V entry, switching, rail supervision, reset button and header, local bulk and slot bypass | One reset source per system. Reuse the selectable through-hole and manual-reset population options. Each CPU card adapts RESET_N to its own timing. |
| Slot 1, one CPU installed | W65C02 or Z80, two-size clock module, CPU-specific GAL, bank registers and address mapper, bus drivers, interrupt adapter | Translate native cycles into qualified requests, byte selects and reads/writes. Keep the 6502 phase timing and Z80 refresh/acknowledge handling local. |
| Slot 2, shared memory | SRAM, boot ROM or flash, data buffers and physical enable logic | Accept translated addresses. Suppress ROM during shadowing and prevent simultaneous data drivers. The CPU translates ROM reads into a physical boot aperture. |
| Slot 3, console and utility | 16550 and dual-size clock, both PPIs, LCD, input adapter and RTC | Keep the RTC with PB0/PB1 and PC3/PC2. This keeps I2C wiring on one card. Check battery replacement access with adjacent cards installed. |
| Slot 4, video and sound | VERA, stereo buffer, reference divider and output jack | Keep the analog path on the video card. Use a separate line-return path into the local ground plane and keep the analog section clear of digital clock fanout. |
| Slots 5 and 6 | Expansion or future storage | Reserve until timing, card pitch and power budget are measured. |

Use IOSEL0 for bank control, IOSEL1 for the UART, IOSEL2 for GPIO and IOSEL3 for VERA. Both processor cards present the low byte, reserve the high byte and take IRQ0_N plus NMI_N. The power feed and reset source are on the backplane. Leave the other interrupt request lines separate until a priority adapter is fitted.

## Decisions before release

1. Use the grounded row B assignment. Confirm six slots. Verify the actual DIN connector pair, keying, card outline, front-panel location, maximum height, support and slot pitch with a mechanical mock-up.
2. The CPU owns the mapper. The memory card owns physical chip selects. Confirm the boot aperture, the $4000 bank window and full RAM mode on both processors.
3. Freeze the first 8-bit cycle truth table, clock ownership, READY behavior, interrupt priority, slot loads and reset release timing. Simulate 6502 read/write qualification and Z80 interrupt acknowledge and refresh cycles before fabrication.
4. Build up a single CPU, memory and console first. Add video after both CPU cards can boot, switch banks and access the RTC.
