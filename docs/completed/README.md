# Completed Plans

Completed investigations are also grouped under [audit](audit/README.md),
[audio](audio/README.md), `hardware/` and `performance/`. Use the
[documentation index](../README.md) for current subject guides and backlogs.

- [Shared file picker](sdk/FILE_PICKER.md): EDIT/VI/MODPLAY integration, auxiliary
  PCM gain data and redraw correction accepted by user report, 2026-12-06.
  Current behavior remains in the [SDK guide](../sdk/FILE_PICKER.md).

- [Shared serial Escape](sdk/SERIAL_ESCAPE.md): bounded raster-clock lookahead,
  compiler/native evidence and scoped VI/EDIT acceptance on both boards,
  2026-12-06. Current behavior remains in the [SDK contract](../sdk/SERIAL_INPUT.md).

- [Shared timed PSG effects](PSG_EFFECTS.md): shared core/presets, BASIC EFFECT/FRAME and native SFXDEMO; all four physical checks passed on both CPUs (2026-12-03). Manifest and automated/hardware results are archived beside the report.

Plans move here when their implementation and required hardware acceptance are
complete. Writing a plan alone does not qualify it. Active follow-up projects
remain in [WORK_STATUS.md](../WORK_STATUS.md) and [ROADMAP.md](../ROADMAP.md).

- [6502 minimal bring-up](6502_MINIMAL_BRINGUP.md): manufactured-PCB CPU, ROM,
  SRAM/MMU, UART and VERA/SD bring-up accepted on hardware.
- [ATtiny input adapter](ATTINY_INPUT_ADAPTER_PLAN.md): implemented transport and
  input integration, with mouse movement/buttons/wheel accepted on both current
  CPUs after flashing the main HEX on 2026-11-28.
- [Keyboard interface](KEYBOARD_INTERFACE_PLAN.md): direct polling retired and
  uniform adapter input/console/app-event integration accepted.
- [SNES wiring](SNES_CONTROLLER_WIRING_PLAN.md): adapter controller path accepted
  and the former direct-polling application retired.
- [RTC](RTC_PLAN.md): core RTC/I2C/date and FAT timestamps accepted; the Z80
  detection report was resolved on 2026-11-28, with a suspected SDA wire swap.
- [Current-board memory banking](MEMORY_BANKING_GAL_PLAN.md): both CPU GAL/MMU
  integrations, 16 KiB window, allocation/catalog and transfer services accepted;
  later caches/performance work remains separate.
- [Accepted input recovery log](INPUT_RECOVERY_LOG.md): completed 2026-11-29
  investigation into BASIC input freezes/overflows/false wheel events, retaining
  intermediate evidence separately from current deployment instructions.

Core architecture and ABI references remain at the docs root. Existing wiring
history and operational references remain in [wiring notes](../wiring/README.md).
Only Z80 currently has an RTC connected; current 6502 absence is expected.

Completed BASIC performance/input milestones and their CSV evidence are indexed
in [docs/basic/completed](../basic/completed/README.md). Active BASIC references
and release gates remain in [docs/basic](../basic/README.md).
