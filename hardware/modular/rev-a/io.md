# Rev A I/O cards

Install one CPU at J1, byte memory at J2 and the [console](console/console.kicad_pro) at J3. Bring up polled serial first. J4 adds [video and stereo](video/video.kicad_pro). The connector pinout is common to all six positions. Install at most one instance of each card. Check the [PLD pin assignments](decode.md) and bus timing before attempting a boot.

## Card orientation

View the component side with DIN J1 at the bottom. In the saved KiCad view DIN is on the right. Rotate the view clockwise by 90 degrees to match the [connector layout](slot-fit.png).

- The console takes a right-angle 2.54 mm FTDI header on its top edge. J18 and the LCD contrast potentiometer remain available. Use a cable to the LCD so the panel clears adjacent parts.
- Along the console's right edge, from top to bottom, are SNES2, SNES1, mouse and keyboard. Both SNES pad rows are 14 mm from that edge. The +5 V pads (pin 1) face each other, 15.5 mm apart. The two pad-row midpoints are 42 mm apart. All 32 SNES and PS/2 pad and hole locations match the 6502 and Z80 layouts after a common translation. The original footprint describes the pin row. The clearance check reserves 39 x 21.5 mm for each socket. Check socket depth, plug strain relief and guide rails with real parts.
- J12-J17 are single-row, right-angle, male headers on the **front** edge. Each has eight contacts at 2.54 mm pitch. From top to bottom they carry PPI 1 ports A, B and C followed by PPI 2 ports A, B and C. Bit 0 is the lower end of each header in the upright component view. Use the printed 0 and 7 markings to orient cables. Select a right-angle plug with the same pin-1 direction.
- The VERA SD, composite, S-video and VGA ports face the **rear**. CN1 stereo exits the same edge below the module. Keep the module area free of any add-on hardware. The module is 96.5 mm tall by 55 mm deep in this orientation. Its I/O edge aligns with the rear of the host board. Allow room for the connector stack above the host PCB and rear cable bends. Check guide lips, standoff height and the adjacent slot with plugs fitted.
- Enable the Drawings layer in KiCad to see the fit outlines. The SNES rectangles are allowances. The VERA perimeter, header registration and standoff centers follow the [rev4 PCB source](https://github.com/jburks/vera-module/blob/rev4-clean/pcb/rev4/vera-module-rev4.kicad_pcb). The connector ends on the diagram show the intended cable directions.

## Serial first

1. With power off, fit the DIN connector, U11 (40-pin PC16550DN), U21 (74HCT14), Y2, R3, R4, R20, FTDI1 and the supply capacitors. Keep the bypass parts at each installed device. Use one 5 V 1.8432 MHz oscillator, full or half size. Confirm its enable pin permits open operation. Fit U14 together with the PPIs to avoid floating chip selects. The other peripheral groups can wait for their tests.
2. FTDI1 is a logic-level header. Connect a 5 V compatible TTL cable. Pin 1 is ground, pin 4 is cable TX into the UART and pin 5 is cable RX from the UART. Pins 2, 3 and 6 are open. Check the adapter pin order and RX voltage rating. Supply the computer from the backplane. Keep J30 and J31 open for polling. J30 pin 1 is an active-high UART interrupt. J31 pin 1 is the RTC multifunction output. Pin 2 on each is ground.
3. Verify 5 V at U11 pin 40 relative to pin 20. Check the clock on pin 16, reset high then low at pin 35, and a low select at pin 14 during UART access. Confirm RD_N or WR_N on pin 21 or 18, respectively, after the address settles. Check bus turnaround with both processors separately.
4. Start with a minimal serial test ROM. The standard system may access VERA during boot. Write 0x55 and 0xAA in turn to the scratch register at $FE27 on 6502 or port $27 on Z80 and read each back. With the 1.8432 MHz oscillator use divisor 3 for 38,400 baud, 8N1, flow control off. Poll transmit ready and repeatedly send ASCII U. Check for a bit time near 26 us at U11 pin 11 and FTDI1 pin 5, then test received characters. [Project serial settings](../../../docs/hardware/VERA_FLASH_BACKUP.md).

## Other console functions

- U12 and U13 provide the two 82C55 ports. J12-J14 and J15-J17 expose ports A, B and C respectively. Check shared LCD, input and RTC wiring before enabling external outputs. J18 uses four data bits and RP1 sets contrast. Confirm the LCD backlight includes suitable current limiting.
- U1 is the battery-backed RTC. Use a non-rechargeable CR2032 in BT1. Verify the actual X1 load specification, oscillator startup and backup operation. U2 buffers PPI1 PB0 and PB1. PC3 and PC2 sense the clock and data lines. J28 pins 1 through 4 are +5 V, ground, data and clock.
- Program U19 with the matching input firmware before fitting it. J20 and J21 take keyboard and mouse. SNES1 and SNES2 are the controller sockets and J22 breaks out controllers 3 and 4. Verify mating orientation, battery access, connector overhang, card guides and adjacent-slot clearance with real parts.

## VERA and audio

Use the [J4 to J5 clearance check](video/slot-clearance.png) and [measurement limits](README.md#vera-height-at-j4) before adding a card at J5.

J23 has two unused positions. VERA pin 1 mates with J23 pin 3 (+5 V). Pin 3 is in the row closest to the DIN connector. The 24 module pads align one-to-one with J23 pins 3 through 26. Check the four standoffs with the module unpowered before installation. Leave JP1 open for polling. Closing it connects VERA to IRQ0_N. Verify the interrupt output type and any other drivers first.

The stereo stage uses a 15k/10k reference, C93/C94 bypass and U3 unity buffers. Use nonpolar C15-C18. CN1 pin 1 is sleeve, pin 2 right and pin 3 left. Verify the jack contacts with a plug. Measure the reference near 2 V and check DC, gain, clipping, channel order and noise into a line input. Test with digital activity on the bus.

## Prototype checks

Confirm clearances and fitted logic timing on the selected parts. With the 10 MHz oscillator and the [CPU-specific wait profile](logic/README.md), measure the select, read-data and write-hold margins at the card pins. Load one card at a time and check reset, far-slot rail voltage and regulator temperature. KiCad ERC uses passive symbols. Its results cover connectivity and cannot establish these margins.
