# Standalone header and bench checks

## Reading the front silkscreen

The pin names follow the component-side view with the connectors at the top. On J10 each odd pad is on the board-edge side, across from the next even pad. Read down the board from A0 and D0. A leading slash marks a low-true signal. The two J10 connectors differ in length and pin assignment. Use the correct CPU column before plugging in an expansion card. [6502 front plot](../output/inspection/6502-front.svg) and [Z80 front plot](../output/inspection/Z80-front.svg) show component-side markings and solder mask openings. Locate pin 1 by its square pad.

| J10 pad | W65C02S | Z80 |
|---|---|---|
| 1, 3, ... 31 | A0 through A15 | A0 through A15 |
| 2, 4, ... 16 | D0 through D7 | D0 through D7 |
| 18 | CLK | CLK |
| 20 | /RD | /RD |
| 22 | /WR | /WR |
| 24 | R/W | /M1 |
| 26 | /RST | /MREQ |
| 28 | /IRQ | /IORQ |
| 30 | RST | /RST |
| 32 | MFP, RTC output | /INT |
| 33 | No pad | GND |
| 34 | No pad | RST |

Use the J26 power header for ground and +5 V. On J11, /IO1 through /IO4 are the four decoded selects common to both pinouts. The 6502 ends with the two PPI selects and ground. The Z80 continues through /IO7. J12-J14 carry ports A, B and C on the first PPI. J15-J17 carry the second PPI. Each row goes from bit 0 on pad 1 to bit 7 on pad 8. PC3 and PC2 on the first PPI also sense SCL and SDA. Check [the timing and interrupt options](Bus-options.md) before reassigning handshake pins.

## Stereo line output

Keep the main VERA connector J23. Its pins 25 and 26 drive separate LM324AN buffers. Both boards route the module directly to the audio buffers. For the PJ-307 footprint use an unpowered continuity test with the actual three-contact stereo plug fully inserted. Check pin numbers against copper because switched contacts differ between socket variants.

| CN1 | Connection | Test with plug inserted |
|---|---|---|
| 1 | GND | Sleeve |
| 2 | AUDIO_R via R16 | Ring, right channel |
| 3 | AUDIO_L via R14 | Tip, left channel |
| 4 and 5 | Isolated pads | No host tracks. Check what the switch does during insertion. |

- Fit nonpolar through-hole capacitors at C15-C18. R90 and R91 set VREF to about 2 V on a 5 V supply. Check that DC level at U3 pins 1 and 7 with silence and near-zero DC at the jack after the output capacitors settle. Check C93 and C94 bypass and C95 supply decoupling.
- Start with a high-impedance line input of at least 10 kilohms. Run a left-only tone, then a right-only tone, then both. Look for clipping at maximum intended VERA volume. The [LM324A](https://www.ti.com/lit/ds/symlink/lm324a.pdf) has limited positive swing at 5 V. The series 100 ohm resistors and 2.2 uF coupling capacitors target a line input. Into 10 kilohms the approximate output corner is 9 Hz including 47 kilohms to ground. With 32 ohm headphones it rises to roughly 550 Hz. A headphone driver would require a separate design decision.
- Listen with silence selected during bank switches, SD transfers, display updates and serial activity. Check the two VERA input traces for digital coupling, the FTDI ground for noise, and the jack for insertion or power-up pops. Verify DC offsets and distortion with the actual cable and load.

## RTC and I2C

- J28, in order from pad 1, carries +5 V, GND, SDA and SCL. The boards use 4.7 kilohm pull-ups to 5 V. U12 PB0 and PB1 feed U2 open-collector buffers and PC3 and PC2 sense SCL and SDA. Include any external pull-ups and device voltage limits when attaching an I2C module. Check rise times on both lines with the expansion devices installed. [TI buffer data](https://www.ti.com/lit/ds/symlink/sn74ls07.pdf)
- For X1 obtain the load capacitance, ESR and lead spacing of the actual 32.768 kHz watch crystal. C14 (10 pF) and C13 (8.2 pF) give about 4.5 pF in series, plus pin and board capacitance. Both signal paths are via-free. Their total lengths including capacitor branches are about 16.7 mm each on 6502 and 13.8 and 15.6 mm on Z80. Check cold startup with fast bus activity, drift against a reference and whether there is a need to shorten the oscillator loop in a later revision. Use the MFP square-wave mode for measurements to avoid loading the crystal. [Microchip oscillator design guidance](https://ww1.microchip.com/downloads/en/DeviceDoc/25010C.pdf#page=16)
- Verify BT1 polarity and retention voltage at U1 pin 3. Start and set the clock, check ST, OSCRUN and VBATEN, remove primary and FTDI power, then check elapsed time immediately after restoring power before any software resets the clock. Repeat after an overnight interval. Check alarm behavior separately from square-wave output on TP102. The [existing driver](../../src/drivers/rtc_mcp7940n.c) handles the clock-start and backup flags. [MCP7940N registers](https://ww1.microchip.com/downloads/en/DeviceDoc/20005010F.pdf#page=14)

## Verification boundary

The routed files passed schematic parity and refill DRC, including the change to the left contact. The existing off-grid schematic warnings remain. Check the installed parts on the first article. Keep the [10 MHz timing and FTDI checks](Power-and-timing.md) in the [release review](../RELEASE.md).
