# Standalone timing links and interrupt pads

[6502 schematic sheet](6502/20_Bus_Timing.kicad_sch) | [Z80 schematic sheet](Z80/20_Bus_Timing.kicad_sch) | [Timing calculations](Power-and-timing.md)

## First assembly at 10 MHz

Use the original CPU-specific GAL image and common MMU image from the repository. Fit the usual 10 MHz Y1 oscillator in either can size and retain the regular UART clock. The new options need no extra ICs.

| Board | Through-hole resistors to fit | Factory copper links to keep | Leave open |
|---|---|---|---|
| 6502 | R110, 4.7 kohm | JP101 and pads 1-2 on JP102, JP105 and JP106 | JP103, JP104 and pads 2-3 on the three selectors |
| Z80 | R110 and R111, both 4.7 kohm | JP101 | JP102-JP106 |

All new JP and TP positions are etched on the **underside**. The short, thin copper neck between two pads marks the factory connection. The unbridged gap is the alternate path. The links and taps require no parts. Follow the existing separate instructions for reset link JP90. With power removed, check continuity across the factory necks, inspect the open gaps and verify the pull-ups before inserting the CPU or VERA. R110 pulls the host interrupt line high. On the Z80, R111 replaces the direct +5 V connection at CPU pin 24.

## CPLD pin use

The pin numbers below are physical PLCC44 socket pins on U16. The repository [MMU fitter](../../src/firmware/MMU/Common/JRE8MMU.fit) marks 1, 12 and 34 unused. All five optional connections on each board end at isolated pads with the default assembly. The [current equations](../../src/firmware/MMU/Common/JRE8MMU.PLD) actively drive pins **27 and 28** with bank status. They are available for reassignment only after replacing those equations. Connecting the old outputs to request lines or strobes risks output contention. JTAG and the MMU inputs remain in use.

Pin 1 is the dedicated input with global clear capability. Global clock pins 2 and 43 carry RAM select and write, respectively. Check the [ATF1504AS pin table](https://ww1.microchip.com/downloads/en/DeviceDoc/ATF1504AS%28L%29-5V-64-Macrocell-CPLD-Data-Sheet-20006580A.pdf#page=16) and actual fitter report for a usable product-term clock path, polarity, initialization and propagation delays. The copper provisions alone cannot establish timing closure.

### Z80

| Link | Bus end, pad 1 | U16 end, pad 2 | Future direction at U16 |
|---|---|---:|---|
| JP102 | U10 pin 24, /WAIT | 34 | Low or high impedance |
| JP103 | CPU clock | 1 | Input |
| JP104 | /M1 | 12 | Input |
| JP105 | /MREQ | 27 | Input after removing BANK_WINDOW |
| JP106 | /IORQ | 28 | Input after removing BANK_EN |

The [Z80 GAL](../../src/firmware/IO/Z80/Z80Decoder.PLD) already supplies qualified RAM and ROM selects to U16. A future controller can use /M1 to identify opcode fetches, qualify memory accesses with the selects and use /IORQ to distinguish I/O from a refresh or interrupt acknowledge. Verify first-sample setup and release at the CPU. Reprogram with JP102-JP106 open and power down before soldering. Enable inputs only after confirming their pin directions. Verify /WAIT releases during reset and idle before bridging JP102 last. Opening JP102 restores the pull-up path.

### W65C02S

| Link | Pad 1 | Pad 2 | Pad 3 |
|---|---|---|---|
| JP102 PHI2 | Y1 raw clock | CPU, U15 and J10 clock | U16 pin 12, future PHI2 output |
| JP103 MASTER | Y1 raw clock | U16 pin 1, future master input | - |
| JP104 R/W | CPU R/W | U16 pin 34, future input | - |
| JP105 WRITE | U15 pin 22 | Shared /WR bus | U16 pin 27, future /WR output |
| JP106 READ | U15 pin 23 | Shared /RD bus | U16 pin 28, future /RD output |

The [6502 GAL](../../src/firmware/IO/6502/6502Decoder.PLD) still generates the default strobes. U16 can sense address-region selection via its RAM and ROM selects. The future scheme would generate a registered PHI2 and qualified strobes from a suitable master source, with a single transfer per stretched access. U16 pin 43 still senses the shared write strobe for bank control. Check MMU writes, reset, read-modify-write cycles, hold, bus release and the clock seen by expansion devices.

The alternate clock and strobes require a new fitted design, timing review and bench tests. A higher-frequency Y1 requires a validated divided path first. Power down before moving any link. Cut 1-2 and check isolation before bridging 2-3. Never bridge both sides of a selector. Do not leave a selector's center floating when powered. To revert, clear 2-3, restore 1-2, reopen the input links and reinstall the original oscillator and logic. A changed CPLD image can alter which other links are safe to use.

## Interrupt access

JP101 carries the existing VERA interrupt from J23 pin 16 to the CPU by default. To isolate VERA, cut JP101 with power removed and verify continuity between TP107 and the CPU. R110 stays on the CPU side. Test pads are separate solder points for probes or future interface wires. The UART, RTC and PPI taps are isolated from the CPU interrupt line.

| Back label | Source | How to use it |
|---|---|---|
| TP101 UART | U11 pin 30 | Active-high interrupt output. Invert and isolate before sharing. |
| TP102 RTC | U1 pin 7, also R5 | Programmable alarm or square wave. Verify mode, polarity, existing pull-up and bus voltage before use. The 6502 also brings this signal to J10 pin 32. |
| TP103 P1A | U12 PC3, J14 pin 4 | Potential group A interrupt. Shared with the I2C clock on U1 pin 6 and U2 pin 2. |
| TP104 P1B | U12 PC0, J14 pin 1 | Potential group B interrupt. Shared with U19 pin 3. |
| TP105 P2A | U13 PC3, J17 pin 4 | Potential group A interrupt. Check port mode and attached hardware. |
| TP106 P2B | U13 PC0, J17 pin 1 | Potential group B interrupt. Check port mode and attached hardware. |
| TP107 IRQ | Active-low CPU interrupt bus | 6502 U10 pin 4 and J10 pin 28, or Z80 U10 pin 16 and J10 pin 32. |

The [UART](https://media.digikey.com/pdf/Data%20Sheets/Texas%20Instruments%20PDFs/PC16550D.pdf) and [PPI handshake outputs](https://www.jameco.com/Jameco/Products/ProdDS/52417OKI.pdf) can drive high. A software mask cannot resolve electrical contention. For future use, combine active-high requests through an inverting open-drain interface or appropriate interrupt controller. Verify VERA's output type before sharing TP107, or isolate VERA first. Check the [RTC](https://ww1.microchip.com/downloads/en/DeviceDoc/20005010H.pdf) alarm and square-wave settings. The PPI taps keep their existing GPIO loads. Reassign those functions before enabling handshake outputs on the same pins. Leave NMI and the input adapter's external interrupt input separate.

## Checks on the routed files

Both four-layer projects passed KiCad 10 zone-refill DRC and schematic parity checks. The GND and +5 V zones each filled as one region. The original comparison of the timing options treated the factory bridges as shorts. The following audio revision changed only the left jack contact and removed the Z80 stereo breakout. The Z80 WAIT strap was checked separately as a resistor to +5 V. Subsequent audio changes use CN1 pin 3 for left and omit the separate VERA breakout. See the [assembly checks](Bring-up.md). Rear copper plots confirmed the factory bridges and rear mask plots confirmed pad access. The existing ERC grid warnings are recorded in the project review. These results cover the PCB design. Validate timing and startup on populated prototypes before production.
