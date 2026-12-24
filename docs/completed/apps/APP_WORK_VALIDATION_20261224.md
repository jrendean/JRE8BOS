# Application follow-up validation, 2026-12-24

Code package: `b4ec2bc` (global wheel preference), including `26402e6` (EDIT
redraw optimization). Earlier hardware acceptance is scoped to `3238b51` in
the [archived physical record](APP_WORK_PHYSICAL_20261224.md).
The user accepts physical redraw speed, wheel inversion and reboot persistence
on both boards. [Follow-up evidence](APP_WORK_FOLLOWUP_PHYSICAL_20261224.md). That run
found the separate [nonroot filename bug](EDITOR_CWD_PATHS_20261224.md); its correction
has its own validation/deployment scope. This report records the preceding
`b4ec2bc` acceptance, while the active manifests advance with subsequent updates.

## Software acceptance

Final validation passes. Results are kept under
`output/logs/editor-wheel-final/`; completed work was retained after an
interruption, and remaining checks completed under its `resumed/` subdirectory.

The root sequence is `make test`: input (including the new preferences fixture),
media, BASIC, control, FAT, PSG, tools, BRICKRUN, RAYCAST, MOD and game settings.
The first run completed input through BRICKRUN and part of RAYCAST. The resumed
compiler lane repeats the interrupted RAYCAST fused fixture, completes the
remaining RAYCAST fixtures, then runs `make test_mod test_game_settings`.
The logs and successful `root-resumed.json` together establish this sequence; there is
no successful exit receipt for the interrupted process itself.
The temporary resume wrapper omitted its repository-path variable after the
RAYCAST models passed; `raycast-mmio.log` records the separately completed final
check. Its failed orchestration receipt is retained as
`root-resume-wrapper-error.json`. The corrected root continuation passes MOD and
settings too. No failed or unfinished check was counted as passing.

Additional gates use the maintained entry points below. Independent CPU editor
groups have unique host executables, object directories and private card images.
The compiler/model/tool lane stays sequential. The emulator archive is rebuilt
only after all guest readers/linkers finish. Shared production artifact and
archive hashes are checked across the resumed parallel groups.
The editor guest runner explicitly overlays the new resident images. Unchanged
diagnostic protocol runners retain their existing staged-SD baseline; their
results cover those diagnostics, while new resident input behavior is exercised
by the real editor guests and direct normalizer/loader fixtures.

```
make test_vi
make test_edit
powershell -ExecutionPolicy Bypass -File scripts/test_file_picker.ps1 -Guest
make test_compiler_paths test_sieve test_veradump test_vera_compat
make test_emulator
```

The full editor matrix passes all 36 workflows: eight VI and ten EDIT cases on
each CPU. All six shared-browser integration workflows pass (three per CPU).
The EDIT matrix includes bounded redraw output/cycle checks and real guest
boot/ECHO/media-refresh/deletion wheel-setting checks. Both compiler model suites
cover clipping/cache failure recovery and wheel parsing/normalization.
Compiler-path, SIEVE, VERADUMP and VERA compatibility gates pass; all 32 emulator
host checks pass. The successful final lane is recorded by its per-step JSON
receipts and `output/experiments/edit-dialog-perf/finish-tools.log`.

Both full memory validators pass: SYSTEM.BIN is 31,997 bytes on 6502 and 26,949
on Z80. Existing auxiliary/transient boundaries and OS ABI $002F are retained.
Measured redraw comparisons remain in [their own report](EDIT_DIALOG_PERF_20261224.md).

## Deployment

Both SD folders and emulator images are staged. All 44 staged artifacts match
their raw builds. The [full deployment manifest](../../apps/APP_WORK_FILES.csv)
records 22 files per CPU. The update changes SYSTEM.BIN, OS/HELP.COM, OS/EDIT.COM,
OS/EDIT.OVL and OS/EDIALOG.OVL on each CPU; remaining package files stay identical
to the physically verified package. Existing OS/WHEEL.CFG files are preserved.
The ten-file delta was recorded at `c21790a`; its on-board CRC observations are
retained in the [physical follow-up](APP_WORK_FOLLOWUP_PHYSICAL_20261224.csv).
The active [update manifest](../../apps/APP_WORK_UPDATE.csv) now describes only the six
files changed by the subsequent filename correction, whose 38 editor and six
browser checks pass. [Current code/deployment evidence](EDITOR_CWD_PATHS_20261224.md).
The [handoff](APP_WORK_ACCEPTANCE_20261224.md#filename-correction-handoff) is complete:
all six corrected-file CRCs and nonroot EDIT/VI load/save checks pass on both
boards. Settings are preserved, scratch files removed and root prompts restored.
No ROM or adapter firmware update or further editor validation is needed.
