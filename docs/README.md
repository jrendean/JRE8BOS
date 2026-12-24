# Documentation

Start with [the contributor guide](CONTRIBUTOR_GUIDE.md), [architecture](ARCHITECTURE.md)
and [development conventions](DEVELOPMENT.md). Use [next work](NEXT_WORK.md) for the single ordered backlog, [work status](WORK_STATUS.md) for acceptance and pending checks, and [the roadmap](ROADMAP.md) for long-term architecture. Older progress logs are [archived](completed/planning/README.md).

| Subject | Current guides |
| --- | --- |
| Core interfaces | [SDK](SDK.md), [ABI](ABI.md), [memory layout](MEMORY_LAYOUT.md), [shared app media](sdk/APP_MEDIA.md), [overlays](sdk/APP_OVERLAYS.md), [serial input](sdk/SERIAL_INPUT.md) |
| BASIC | [Reference, compatibility and current evidence](basic/README.md) |
| Native games | [Development rules](games/GAME_DEVELOPMENT.md), [BRICKRUN](games/BRICKRUN.md), [BOS BREACH / RAYCAST](games/RAYCAST.md), [shared settings](games/GAME_SETTINGS.md), [delivery plan](games/GAME_PLAN.md) |
| Audio | [MODPLAY](audio/MODPLAY.md), [LM324 hookup](audio/VERA_AUDIO_QUICKSTART.md) |
| Utilities | [VI editor](apps/VI.md), [EDIT editor](apps/EDIT.md), [shared file picker](sdk/FILE_PICKER.md), [wheel direction](sdk/INPUT_PREFERENCES.md) |
| Hardware | [Wiring](wiring/README.md), [in-system programming](hardware/IN_SYSTEM_PROGRAMMING.md), [interrupt design](hardware/INTERRUPT_ARCHITECTURE.md), [VERA revision/SPI questions](hardware/VERA_SPI_REVIEW.md), [read-only VERA flash backup](hardware/VERA_FLASH_BACKUP.md), [installed VERA compatibility](hardware/VERA_COMPATIBILITY.md) |
| Tools and measurements | [PC-to-SD upload](tools/SD_UPLOAD.md), [Build output layout](BUILD_OUTPUT.md), [AVR tools](toolchains/AVR_TOOLCHAIN_WINDOWS.md), [future CPU toolchains](toolchains/PLANNED_CPU_TOOLCHAINS.md), [BENCH](performance/BENCH.md), [SIEVE](performance/SIEVE.md), [boot checks](BOOT_SMOKE_TEST.md) |
| Code audit | [Scope and progress](audit/CODE_AUDIT.md), [findings](audit/CODE_AUDIT_FINDINGS.md), [current review](audit/CODE_AUDIT_FINAL.md), [technology decisions](audit/CODE_AUDIT_TECHNOLOGY.md) |
| Emulator | [Build/run guide](../emulator/README.md), [accuracy limits](../emulator/docs/ACCURACY.md), [paused work](../emulator/docs/PAUSED.md) |
| Completed work | [Milestones](COMPLETED.md), [archived plans](completed/README.md), [audit reports](completed/audit/README.md), [audio investigations](completed/audio/README.md), [BASIC evidence](basic/completed/README.md) |

Current guides belong in subject folders. Move completed investigations with their
CSV evidence, and repair links and scripts that write reports in the same change.
Archived hardware checklists describe their own changes; they are not cumulative
requirements for every later release. Keep current deployment identities separate
from historical manifests. Unresolved questions stay visible in active backlogs.
