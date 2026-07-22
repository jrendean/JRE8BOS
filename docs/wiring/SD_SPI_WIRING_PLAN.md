# SD SPI Wiring Plan (Approved Pin Map)

Date: 2026-07-08
Project: JRE8BOS
Status: Historical reference; not used by current ROM/system builds

## Scope
This note captures the former SD-over-GPIO-SPI pin map and wiring guidance for:
- 6502 system (6522 VIA)
- Z80 system (8255 PPI)

Current software uses VERA SD on both 6502 and Z80. The GPIO SD/SPI backend has
been removed from current ROM and `SYSTEM.BIN` builds to keep the images smaller
and to align the two platforms.

Software path assumptions:
- Historical SD-first GPIO SPI approach
- Current active boot path uses VERA SD
- ROM loads `STAGE0.BIN`; stage zero loads `SYSTEM.BIN`

## Platform Constraints (Existing Usage)
- 6502: VIA2 Port A is already in active use for LCD + LED and should remain unchanged.
- 6502: SD GPIO SPI is assigned to VIA1 Port B.
- Z80: 8255 Port A and Port C control bits used by LCD flow should remain unchanged.
- Z80: the provisional PS/2 keyboard map in
  [PS2_KEYBOARD_WIRING_PLAN.md](PS2_KEYBOARD_WIRING_PLAN.md) uses PC2 as
  PS2 clock sense, which conflicts with the SD write-protect assignment below.

## Approved Pin Map

### 6502 + 6522 VIA1
- PB0 -> SD SCK
- PB1 -> SD MOSI (DI)
- PB2 <- SD MISO (DO)
- PB3 -> SD CS
- PB4 <- SD CD (Card Detect, optional logic but wired in v1)
- PB5 <- SD WP (Write Protect, optional logic but wired in v1)
- PB6/PB7 reserved

Software note: the current 6502 build leaves CD/WP checks disabled by default
(`SPI_HAS_CD`/`SPI_HAS_WP` are 0), so PB4/PB5 may be wired now and enabled
later after the input polarity/pull-ups are confirmed.

### Z80 + 8255
- PB0 -> SD SCK
- PB1 -> SD MOSI (DI)
- PB2 -> SD CS
- PC0 <- SD MISO (DO)
- PC1 <- SD CD
- PC2 <- SD WP (conflicts with provisional PS2_CLK sense; final board should choose one or remap)
- Keep PC4/PC5/PC6 untouched for current LCD control behavior

## Electrical Requirements (Both Boards)
- SD card logic is 3.3V.
- Host GPIO is currently 5V on both platforms.
- Add level shifting for 5V -> 3.3V lines:
  - CS, SCK, MOSI (mandatory)
- Ensure MISO line from SD is valid at CPU-side logic-high threshold.
- Provide stable 3.3V regulator rail sized for SD current peaks.
- Place local decoupling capacitors near SD socket/regulator.
- Add pull-up on CS (recommended).

## Suggested Connector-Level Signal List
- VCC_3V3
- GND
- SD_CS
- SD_SCK
- SD_MOSI
- SD_MISO
- SD_CD
- SD_WP

## Software Interface Expectations
Planned generic SPI API direction:
- `set_cs(level)`
- `set_clk(level)`
- `set_mosi(level)`
- `read_miso()`
- `delay_half_cycle()`
- Byte transfer in SPI mode 0

Planned SD block interface:
- Card init sequence (CMD0/CMD8/ACMD41)
- Single/multi-block read (CMD17/CMD18/CMD12)
- 512-byte LBA read API for upper block-device layer

## Bring-Up Checklist
1. Verify no conflict with existing LCD/LED/UART pins.
2. Verify 3.3V rail under SD access current.
3. Scope SCK/MOSI/CS at low speed and confirm SD responses.
4. Confirm MISO logic-high is recognized by host input.
5. Validate card detect and write-protect input behavior.
6. Run low-speed SD init first; only then increase SPI rate.

## Open Items (Pre-Implementation)
- Confirm exact level-shifter part(s) per board.
- Confirm CD/WP polarity and pull-up/pull-down strategy.
- Confirm PCB or wiring harness pinout naming conventions.
