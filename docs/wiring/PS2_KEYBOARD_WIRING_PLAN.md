# PS/2 Keyboard Wiring Plan

Date: 2026-07-11
Project: JRE8BOS
Status: Initial draft for software bring-up and hardware conflict review

## Scope
This note captures the current PS/2 keyboard wiring assumptions for:
- 6502 system using a 6522 VIA
- Z80 system using an 8255-style PPI

The software driver is a shared C driver with platform callbacks for:
- pull clock low / release clock
- pull data low / release data
- read clock
- read data
- short timing delay

## PS/2 Electrical Model
- PS/2 clock and data are open-collector/open-drain style signals.
- The host and keyboard both release a line for logic high and pull it low for logic low.
- Add pull-ups on both clock and data. Typical values are in the 4.7k to 10k range.
- The keyboard needs 5V and GND.
- Do not actively drive PS/2 clock or data high; release the line instead.

## Suggested Connector-Level Signal List
- VCC_5V
- GND
- PS2_CLK
- PS2_DATA

For a mini-DIN PS/2 connector, verify pin numbering against the exact jack footprint before wiring. Pin numbering mistakes are very easy here.

## 6502 + 6522 VIA2 Current Software Map
The current 6502 platform shim follows the working JRE6502 keyboard reference:

- VIA2 PA6 <-> PS2_CLK
- VIA2 PA7 <-> PS2_DATA

Software constants:
- `PS2_CLK = 0x40` in `src/platform/6502/common/platform_6502.c`
- `PS2_DATA = 0x80` in `src/platform/6502/common/platform_6502.c`

Open-collector behavior is implemented by:
- output low when the host pulls the line low
- input/released when the host lets the line go high

### 6502 Conflict Notes
- VIA2 Port A is also used by the LCD and LED path.
- PA6 and PA7 are currently LCD data bits in the existing LCD wiring.
- Treat this map as a software-compatible first bring-up target, not a final combined LCD + PS/2 board pinout.
- Before permanent wiring, decide whether PS/2 moves to unused VIA pins or LCD/keyboard are mutually exclusive on this board revision.

## Z80 + 8255 Provisional Software Map
The current Z80 platform shim uses Port B outputs to pull PS/2 lines low and Port C inputs to read line state:

- 8255 PB6 -> PS2_CLK pull-low control
- 8255 PB7 -> PS2_DATA pull-low control
- 8255 PC2 <- PS2_CLK sense
- 8255 PC3 <- PS2_DATA sense

Software constants:
- `PS2_CLK_OUT = 0x40` in `src/platform/z80/common/platform_z80.c`
- `PS2_DATA_OUT = 0x80` in `src/platform/z80/common/platform_z80.c`
- `PS2_CLK_IN = 0x04` in `src/platform/z80/common/platform_z80.c`
- `PS2_DATA_IN = 0x08` in `src/platform/z80/common/platform_z80.c`

Use open-collector buffering or equivalent transistor/MOSFET stages so PB6/PB7 only pull the PS/2 lines low. Do not wire a push-pull output directly to PS/2 clock/data unless the output is only ever driven low or tri-stated.

### Z80 Conflict Notes
- PC2 is currently also listed as SD write-protect in the SD SPI wiring plan.
- PB6/PB7 were previously reserved in the SD SPI plan and are available from that perspective.
- Treat PC2/PC3 as provisional until the final SD CD/WP and PS/2 input allocation is settled.

## Bring-Up Checklist
1. Verify keyboard 5V and ground before connecting clock/data.
2. Confirm pull-ups on PS2_CLK and PS2_DATA.
3. Confirm host outputs release high and only pull low.
4. Scope idle state: both clock and data should rest high.
5. Call `platform_ps2_keyboard_init()`.
6. Try raw scancode reads before ASCII translation.
7. Confirm make/release sequences for Shift, Ctrl, letters, Enter, Backspace, and Escape.
8. Only then route PS/2 into console input policy.

## Open Items
- Pick final non-conflicting 6502 pins if LCD and PS/2 must be usable at the same time.
- Pick final Z80 8255 input pins that do not collide with SD card-detect/write-protect.
- Decide whether PS/2 should be polled, interrupt-driven, or buffered by a small input queue.
- Add a small keyboard test command/app once the boot-services/OS routing decision is made.
