# FAT mutation entry reuse

2026-12-05. Implemented, automatically validated and hardware-accepted: the user
reports the scoped round trip passed on both physical CPUs. Baseline: fresh
`ac7ed4d` builds with unchanged compiler
flags. This batch follows the accepted ROM/SD audit and SNES firmware fix.

## Change and boundaries

DEL, REN and RMDIR already resolve a short name to a directory sector and byte
offset. Their mutation routines then duplicated a scan through that sector.
`src/drivers/fat_entry_reload.c` now reloads and verifies the exact located slot.
It shares name/type validation without adding a directory traversal abstraction,
callbacks, buffers or persistent state. It is linked only into the five consumers
below; ROM, SYSTEM and other app/overlay builds do not link it.

The internal offset comes from `fat_find_in_location`: a 32-byte entry inside
a 512-byte sector. A changed/deleted/invalid slot is rejected rather than searching
for another matching entry. This assumes the existing single-writer filesystem;
it does not add locking or support concurrent external modification of the card.

Permission masks remain in each operation. REN still checks destination conflicts
and preserves metadata outside the name. DEL and RMDIR still commit the deleted
directory entry before freeing the chain. RMDIR's emptiness walk overwrites the
shared sector buffer, so its second parent-sector read and name verification are
retained. Existing error mapping and failure/cleanup boundaries are preserved.
COPY and MOVE link DEL for overwrite/cleanup and therefore benefit too.

| Utility | 6502 bytes saved | Z80 bytes saved |
| --- | ---: | ---: |
| COPY | 75 | 60 |
| MOVE | 75 | 60 |
| DEL | 75 | 60 |
| REN | 90 | 71 |
| RMDIR | 86 | 78 |

BSS is unchanged in every build. Exact linked sizes, BSS and new hashes are in
[FAT_MUTATION_RESULTS.csv](FAT_MUTATION_RESULTS.csv). Both platform memory gates
pass. The ROM, SYSTEM, BASIC/FWRITE, input firmware and public ABI are unchanged.

## Validation and reproduction

All 30 FAT scenarios pass with cc65/sim65 and the production Z80 compiler/ticks.
The three added scenarios reuse the existing memory-disk/failure fixture. They
cover the last directory slot beyond deleted/LFN entries, permission denial,
rename conflicts/metadata preservation, non-empty directories, read failures at
reload boundaries, failed publication before chain freeing, neighbor preservation
and both FAT copies. The same three contract scenarios also pass against the old
driver sources; this refactor does not depend on changing their expected behavior.

The unchanged emulator runs the linked utility round trip below on both CPUs,
before and after the refactor, with private disposable SD images. Whole-command
cycle/read observations are retained in [FAT_MUTATION_TIMING.csv](FAT_MUTATION_TIMING.csv).
They include executable loading, serial output and SD service and are quantized
by the host harness. They show no material command-level throughput change;
the demonstrated benefit is smaller code and removal of redundant slot scanning.
These are not isolated directory-kernel timings or new physical timing claims.

```powershell
make -o system_6502 app_6502_COPY app_6502_MOVE app_6502_DEL app_6502_REN app_6502_RMDIR
make -o system_z80 app_z80_COPY app_z80_MOVE app_z80_DEL app_z80_REN app_z80_RMDIR
powershell -File scripts/test_fat.ps1
. scripts/toolchain.ps1
$null=Build-HostGuestHarness -Destination output/tests/fat-audit-guest.exe
tests/basic/smoke.ps1 -Executable output/tests/fat-audit-guest.exe -Case fat-mutation
```

The focused build commands intentionally reuse the accepted SYSTEM artifacts.
For a clean checkout, build the normal platform artifacts and bank probes first;
see the contributor guide and `scripts/build_bank_probe.ps1`. For measurements,
build `ac7ed4d` in a separate checkout/archive with the same tools/flags. To rerun
the before guest comparison, pass its output directory as `-NativeRoot` to the
current smoke script. `$env:JRE8BOS_BASIC_TIMING='1'` enables command counters.

## One hardware check per CPU

Copy these five matching files from `output/sd/<cpu>/OS` into the board's OS
folder: `COPY.COM`, `MOVE.COM`, `DEL.COM`, `REN.COM`, `RMDIR.COM`.
No ROM flashing, SYSTEM replacement, ATtiny update or BASIC/audio/game battery
is needed for this batch. Refreshed managed emulator images include these files.

Use a free scratch-directory name (`FATCHK` below). Run this block one line at a
time, or paste using the terminal's established pacing:

```
MKDIR FATCHK
ECHO FAT OK >FATCHK/A.TXT
COPY FATCHK/A.TXT FATCHK/B.TXT
REN FATCHK/B.TXT C.TXT
MOVE FATCHK/C.TXT FATCHK/D.TXT
TYPE FATCHK/D.TXT
DEL FATCHK/*.TXT
RMDIR FATCHK
```

Expect `FAT OK` from TYPE and no errors; the final RMDIR removes the scratch
directory. Report the result for each CPU. Automated tests cover injected I/O
failures; no manual failure or Ctrl-C timing experiment is requested here.

## Remaining review

Read-only root/subdirectory iteration, legacy ROM lookup and insertion scans
remain separate candidates. Insertion seeks free slots and may grow a chain;
lookup and emptiness scans have different termination/filtering rules. They are
not merged in this batch. Keep per-command permission and publication policies
separate unless a further measured refactor preserves those contracts.
