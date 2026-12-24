# Editor paths outside the root directory

The 2026-12-24 board follow-up exposed an existing shared VI/EDIT path error:
launching EDIT from `OS` with an absolute path to a file elsewhere could load
a new/wrong buffer and fail its save. With a root `EDIT.TXT` and a different
`OS/EDIT.TXT`, `CD OS` followed by `EDIT /EDIT.TXT` loaded the OS-directory decoy
in the emulator. Both physical boards reported a failed save for a disposable
file outside OS. Its original CRC remained unchanged; the scratch directories
were removed and both boards returned to root prompts. [Physical evidence](APP_WORK_FOLLOWUP_PHYSICAL_20261224.csv).

## Cause and correction

Editor buffer names are canonical, root-relative paths. OS file-open and FWRITE
services accept user paths, so passing a canonical name without root
qualification resolved it against the current directory again. Default saves
also resolved their already-canonical buffer name again during preparation.

Only newly typed requests now pass through path resolution. Default saves copy
the canonical buffer name. The loader prepends `/` in its existing 512-byte read
buffer before opening, and the fixed frontend prepends `/` in the consumed
40-byte command buffer before calling FWRITE. The path remains separate from
the source-data transfer scratch. Neither prefix needs another allocation, and
the full 31-byte canonical-path limit is retained. Compile-time bounds protect
both temporary representations. The state layout, private format 16, FWRITE
contract and OS ABI $002F remain unchanged; BASIC's writer calls are unaffected.

On 6502, synchronous bank-transfer and allocation helpers use small static
locals to recover stack-indexing code size. These helpers cannot reenter;
initializers still run on each call. Both CPU model/lifecycle fixtures
exercise allocation/release and repeated launches.

| CPU | EDIT COM / BSS / fixed end | VI COM / BSS / fixed end | ELIB payload / BSS / end |
| --- | --- | --- | --- |
| 6502 | 4233 / 626 / $3FFB | 3953 / 626 / $3EE3 | 14428 / 672 / $7CFC |
| Z80 | 3096 / 615 / $3B7F | 2734 / 615 / $3A15 | 11963 / 512 / $72BB |

The 6502 frontend and ELIB retain five and four bytes of headroom respectively.
No memory boundary or assembly implementation changes. UI, dialog, FWRITE and
picker artifacts remain byte-identical to the preceding package; only EDIT.COM,
VI.COM and ELIB.OVL change on each CPU.

## Validation and deployment

The `edit-cwd-paths` guest case reproduces the old wrong-file load and checks
the fixed real systems: absolute EDIT and VI load/save, parent-relative paths,
absolute Open with buffer return, the full 31-byte canonical name, relative VI
open, relative Save as and subsequent save. Same-named decoys must retain their
contents. It uses private card images. Run either CPU with:

```
powershell -ExecutionPolicy Bypass -File scripts/test_editor_guest.ps1 -Editor EDIT -OnlyCase edit-cwd-paths -Machine 6502
```

Code package `3957384` passes both full CPU path cases, both compiler
model/lifecycle suites and both complete memory validators. All 38 editor and
six browser workflows pass under `output/logs/editor-cwd-paths/final/`.
`acceptance.json` aggregates the seven successful final group receipts and
checks unchanged shared production/core hashes. Independent CPU/case jobs have
isolated executables, objects, images and screenshot names. The preceding full
root and 32-host acceptance remains applicable: this change touches only the
shared editor frontend, loader and command preparation.
The new Save-as fixture explicitly moves to column zero before its second
insertion; its initial cursor-position assumption was corrected and only that
path case rerun. Successful `paths-*.json` receipts retain that distinction from
the first fixture run. No product-code change was needed for the fixture fix.

The corrected package is staged in both SD folders and emulator images; all 44
staged/raw identities match. [Six-file delta](../../apps/APP_WORK_UPDATE.csv).

The user installed the update on both boards, 2026-12-24. All six changed-file
CRCs match. From the OS directory, EDIT loads the intended absolute-path file,
saves a prefix edit and quits; its saved CRC is correct. VI loads that file,
uses parent-relative Save as, performs a subsequent save, then quits. CRCs
verify both its new file and the unchanged original. Both wheel-setting CRCs
remain 372543EE before/after; no setting is written by these checks. All scratch
files/directories are removed, both boards return to root prompts and both
serial ports are released. [Fourteen passing physical observations](EDITOR_CWD_PATHS_PHYSICAL_20261224.csv).

The filename correction is accepted. Renderer and wheel acceptance remain
closed; no further editor or card-update checks are pending for this sequence.
