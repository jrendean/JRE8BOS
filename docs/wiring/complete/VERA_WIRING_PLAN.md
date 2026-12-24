# VERA Wiring Plan

Date: 2026-06-23
Project: JRE8BOS
Status: active wiring/decode reference for the current VERA-backed boot and
console path

## Purchased Module And References

Purchase source confirmed by the user on 2026-11-23:
[Wavicle's VERA 8-bit Video Card on Tindie](https://www.tindie.com/products/wavicle/vera-8-bit-video-card/).
The module's source repository identified by the user is
[jburks/vera-module](https://github.com/jburks/vera-module).
Record the actual PCB revision and installed firmware separately; neither a
store listing nor a repository's default branch identifies the shipped image.

Tindie returned gateway errors during review. Supplemental seller information
was available on [Wavicle's Lectronz product listing](https://lectronz.com/products/vera-8-bit-video-card),
reviewed 2026-11-23. That listing advertises X16 firmware enhancements, graphics
helpers (line/polygon/affine/fill/multiply), 5V sync outputs, ESD protection,
an external-SD connector and a digital A/V expansion connector. It describes
16-voice PSG and stereo PCM; ADPCM is listed as future work. These are seller
claims for the advertised product, not verification of the unit purchased.
The digital connector is intended for a future daughterboard, not proof of
built-in HDMI output. Its 5V sync claim does not establish CPU-bus voltage levels.

This enhanced feature list means the old `rev4-clean` source is a provisional
baseline. Newer X16-derived firmware must remain in emulator scope. The
[SPI/source review](../../hardware/VERA_SPI_REVIEW.md) records pinned sources and the
guest driver's suspected SPI bit mismatch.

## Check Firmware On The Physical System

Physical observation reported 2026-11-28: `VERA version bytes (hex): 56 30 9C 01`.
The documented byte mapping decodes this as 48.156.1. Retain the exact bytes:
the inspected [upstream top.v](https://github.com/X16Community/vera-module/blob/main/fpga/source/top.v)
defines 48.0.1, so this observation does not identify a stock upstream release
or a bitstream hash. Repeat on both CPUs and record consistency before using
it to choose firmware-specific behavior. No firmware update is implied.

Run the existing diagnostic from the JRE8BOS shell on either CPU:

```text
UTILS\VERA PSG STATUS
```

It selects version bank DCSEL 63 with CTRL `$7E`, reads offsets `$09-$0C`,
restores the saved CTRL selection, and reports version bytes if the first byte
is `$56` (`V`). The remaining three bytes are major/minor/build in hexadecimal.
Example `56 30 00 01` means **48.0.1**; this is illustrative, not an expected
version assigned to this board. The command then reads the channel-0 VRAM
mirror; it does not start or alter PSG tones. It changes the VRAM address-port
selection for those mirror reads, so use it from the shell, not during an app.
See [app_vera_psg.c](../../../src/apps/common/app_vera_psg.c) and the
[VERA version-register reference](https://github.com/X16Community/x16-docs/blob/master/X16%20Reference%20-%2009%20-%20VERA%20Programmer%27s%20Reference.md).

Older cores may print `VERA version register unavailable on this core`; that
does not identify a specific version or mean the module is faulty. Record the
full output, CPU board, PCB silkscreen revision and any known firmware history
when hardware access returns. No firmware flashing is needed for this check.

## Scope
This plan defines a practical wiring target for attaching a VERA (Video Embedded Retro Adapter) module to both supported JRE8BOS systems:
- 6502 build
- Z80 build

It aligns with the current software defaults in the codebase:
- 6502 VERA MMIO base: `0xFE60` in `src/platform/6502/common/platform_6502.c`
- Z80 VERA I/O base: `0x60` in `src/platform/z80/common/platform_z80.c`
- Current module register window: offsets `0x00` through `0x1F`, selected by A0-A4.
  Text registers are in `src/drivers/driver_vera_text.c`; SPI is at `0x1E/0x1F`.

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
- `0x09` DC_VIDEO (DCSEL 0)
- `0x0A` DC_HSCALE (DCSEL 0)
- `0x0B` DC_VSCALE (DCSEL 0)
- `0x0C` DC_BORDER (DCSEL 0)
- `0x0D` L0_CONFIG
- `0x0E` L0_MAPBASE
- `0x0F` L0_TILEBASE
- `0x12/0x13` L0_VSCROLL

The active decode covers all 32 offsets, including SPI at base + `0x1E/0x1F`.
Earlier `+0x28..+0x2E` notes were obsolete and did not match current software.

## 6502 Wiring Plan (Memory-Mapped)
### Addressing and decode
- Map VERA at CPU address base `0xFE60`.
- Active decode window: `0xFE60..0xFE7F`.
- Use `A0..A4` to select VERA internal register offsets.

### Bus connections
- CPU `D0..D7` <-> VERA `D0..D7`
- CPU `A0..A4` -> VERA register select/address pins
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
- Active I/O decode window: `0x60..0x7F`; upper-port aliases follow the CPU GAL.
- Use `A0..A4` for VERA register offset select.

### Bus/control connections
- Z80 `D0..D7` <-> VERA `D0..D7`
- Z80 `A0..A4` -> VERA register select/address pins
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
