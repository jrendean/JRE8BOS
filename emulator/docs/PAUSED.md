# Emulator checkpoint and deferred work

**Resumed 2026-12-11 by explicit user instruction.** This page retains the
historical pause and its resume inventory. Current execution and hardware
identity are in [WORK_STATUS](WORK_STATUS.md); the old pause no longer blocks
the authorized existing-system work. New processors/platforms remain excluded.

Paused at the user's request on 2026-11-25. Active development moves to
[portable BASIC](../../docs/basic/BASIC_PLAN.md). Existing emulator builds remain
available for running software; using them for BASIC acceptance is not a
restart of the emulator workstream.

Documentation review, 2026-11-29: this pause remains in effect. The existing
emulator is also used for VI and shared-service guest tests. The ongoing
[guest performance/memory work](../../docs/NEXT_WORK.md) may produce hardware
comparison evidence for ACCURACY.md; do not treat faster guest programs as
proof of more accurate device timing or resume emulator implementation implicitly.

## Working baseline

- Native Windows/MSVC console and three-window desktop; per-CPU settings,
  10 MHz default, optional serial, buffered paints, collapsible information,
  VERA up to 2x scale and an HD44780-style 20x4 display.
- 65C02 and Z80 boot unchanged ROM, STAGE0 and SYSTEM through VERA SPI/FAT SD.
  MMU/banks, timed UART, initial RTC/I2C/LCD, adapter packets, graphics and
  PSG/PCM are implemented at the fidelity recorded in the accuracy matrix.
- Last completed acceptance: all 11 native CTest cases, both desktop profiles,
  unchanged LCD app with four-row wrapping, VERA diagnostics and GAME /verify
  on both 10 MHz CPUs. Initial GAME frames match across CPUs. Test captures:
  `output/emulator/desktop-smoke/fdd834a16bb94255b11291ef1c6eb46c/` and
  `output/emulator/vera-apps/7a6ef5e1fb6a45988a6829602470e3ba/`.
- Hardware interrupts remain disconnected in shipped profiles. Device status
  still advances and can be polled. Do not enable IRQs to fix guest behavior.

## Resume backlog

The [accuracy matrix](ACCURACY.md) is authoritative for individual limitations;
the [implementation plan](IMPLEMENTATION.md) retains the delivery sequence.

1. LCD: display/entry shifting, complete data reads/address stepping, 5x10 mode,
   busy/reset edge cases; confirm physical geometry, character ROM and oscillator.
2. MCP7940N: alarms, calibration, MFP, register masks, coherent reads, oscillator
   and battery/power-fail domains, persistence; test against installed hardware.
3. SD: persistent write overlays with explicit save/discard policy and base-image
   identity checks; multi-block reads, SDSC, capacity/CSD consistency, commands,
   CRC/error/power cases. Current writes disappear when the session closes,
   including BASIC SAVE files. BASIC now tests real SAVE/LOAD, shorter/empty
   replacement and overlay recovery against the existing emulator models;
   this guest acceptance does not resume device feature work. See
   [the BASIC checks](../../tests/basic/README.md).
4. Installed VERA compatibility: obtain hardware firmware/version observations
   using `UTILS\VERA PSG STATUS`; reconcile module firmware/FX and SPI control
   bit definitions against the pinned rev4 reference. Preserve guest hardware
   code until evidence justifies changes. Close physical fetch/arbitration,
   sprite budget, audio/noise pipeline and reset/reconfiguration timing gaps.
   Composite/interlace and FX are not implemented.
5. Input: actual ATtiny firmware execution and PS/2 electrical protocol/timing,
   keyboard coverage/layouts, hotplug/debounce/timeouts; configurable bindings
   and physical gamepad/speaker tests. Current host packet emulation is functional.
6. CPU/board accuracy: independent conformance and trace comparison, exact Z80
   part, wait/bus arbitration, floating bus, reset/power domains, measured clocks.
7. Desktop: fuller terminal/scrollback, audio/device recovery and host input
   edge cases. Retain changed-only repainting and per-CPU preferences.
   The older desktop smoke fixture assumes exactly five SD root entries;
   replace its literal DIR count when accepting staging layouts with new
   directories such as the BASIC examples. BASIC has its own isolated guest
   acceptance under `tests/basic/` without that root-entry assumption.
8. Debugger with side-effect-free inspection, versioned full snapshots including
   device half-transactions and SD overlay, deterministic input replay and hashes.
9. Additional CPU profiles only when wiring, memory map and app ABI are defined;
   then equivalent boot/device acceptance, packaging and portable headless CI.

Every resumed item needs a runnable acceptance check and an accuracy-matrix
update. New system functionality must be covered in the emulator or recorded
as an explicit linked backlog item. BASIC itself executes as guest software;
do not add interpreter services or host filesystem shortcuts to the emulator.
