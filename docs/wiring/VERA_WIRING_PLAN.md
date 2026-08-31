# VERA Wiring Plan

Date: 2026-06-23
Project: JRE8BOS
Status: active wiring/decode reference for the current VERA-backed boot and
console path

## Scope
This plan defines a practical wiring target for attaching a VERA (Video Embedded Retro Adapter) module to both supported JRE8BOS systems:
- 6502 build
- Z80 build

It aligns with the current software defaults in the codebase:
- 6502 VERA MMIO base: `0xFE60` in `src/platform/6502/common/platform_6502.c`
- Z80 VERA I/O base: `0x60` in `src/platform/z80/common/platform_z80.c`
- VERA register offsets used by driver: `0x00` through `0x2E` in `src/drivers/driver_vera_text.c`

## Assumptions
- VERA is externally clocked per module design and provides VGA output.
- Text output is write-only from JRE8BOS right now.
- No VERA interrupt handling is required for current command set.
- Host systems are potentially 5V; VERA side is typically 3.3V logic.

## Required VERA Registers (Current Driver)
The current text driver writes these VERA registers:
- `0x00` ADDR_L
- `0x01` ADDR_M
- `0x02` ADDR_H
- `0x03` DATA0
- `0x05` CTRL
- `0x28` DC_BORDER
- `0x29` DC_HSCALE
- `0x2A` DC_VSCALE
- `0x2B` DC_VIDEO
- `0x2C` L0_CONFIG
- `0x2D` L0_MAPBASE
- `0x2E` L0_TILEBASE

Address decode therefore must support at least base + `0x2E`.

## 6502 Wiring Plan (Memory-Mapped)
### Addressing and decode
- Map VERA at CPU address base `0xFE60`.
- Decode a window that includes `0xFE60..0xFE8F` (or any equivalent containing `+0x2E`).
- Use `A0..A5` to select VERA internal register offsets.

### Bus connections
- CPU `D0..D7` <-> VERA `D0..D7`
- CPU `A0..A5` -> VERA register select/address pins
- Address decoder output -> VERA chip select
- CPU `R/W` and bus phase/timing signal (for valid write strobe) -> VERA control inputs
- System reset -> VERA reset

### Optional signals
- VERA interrupt output -> CPU IRQ/NMI (optional, not used yet)

### VGA side
- Connect VERA VGA outputs to VGA connector:
  - `R`, `G`, `B`
  - `HSYNC`, `VSYNC`
  - `GND`
- Follow your specific VERA board pin labels.

## Z80 Wiring Plan (I/O-Mapped)
### Port decode
- Map VERA base I/O port to `0x60`.
- Decode an I/O window that includes `0x60..0x8F` (or equivalent containing `+0x2E`).
- Use `A0..A5` for VERA register offset select.

### Bus/control connections
- Z80 `D0..D7` <-> VERA `D0..D7`
- Z80 `A0..A5` -> VERA register select/address pins
- I/O decode (`IORQ` + address) -> VERA chip select
- `WR` (and optionally `RD`) -> VERA control strobes
- System reset -> VERA reset

### Optional signals
- VERA interrupt output -> Z80 interrupt input (optional, not used yet)

### VGA side
- Connect VERA VGA outputs to VGA connector (`R/G/B/HSYNC/VSYNC/GND`) per module pinout.

## Power and Level Shifting (Important)
- Most VERA modules are 3.3V devices.
- If host bus is 5V TTL:
  - Shift host -> VERA control/address/data lines down to 3.3V.
  - Confirm VERA -> host high-level voltage is acceptable to host input thresholds.
- Provide a stable 3.3V rail with local decoupling near VERA.

## Bring-Up Checklist
1. Verify decode range and base address/port match software constants.
2. Verify reset wiring and that VERA leaves reset cleanly.
3. Verify VERA clock source meets module requirements.
4. Verify voltage compatibility and level shifting.
5. Verify VGA cable/monitor sync with known-good test output.
6. Boot JRE8BOS and run:
   - `vera clear`
   - `vera echo hello world`
   - `vera goto 10,5`
   - `vera echo cursor test`

## Software Constants to Change If Needed
If your hardware decode uses different locations, update:
- 6502 base in `src/platform/6502/common/platform_6502.c` (`VERA_BASE`)
- Z80 base in `src/platform/z80/common/platform_z80.c` (`VERA_BASE_PORT`)

## Notes
- This plan is bus-level and decode-level by design so it can fit multiple VERA board variants.
- If you share the exact VERA module part number and pinout, this file can be revised to a full pin-by-pin netlist.
