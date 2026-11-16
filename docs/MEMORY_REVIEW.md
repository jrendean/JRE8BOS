# Memory Review After Ctrl-C

Status: measured baseline and next work, 2026-11-15. Ctrl-C's first milestone
and the GAME demo are accepted. No memory-saving implementation is claimed here.

## Current Release Baseline

Measured from `output/6502/sys.map`, `COPY.map`, `MOVE.map` and both resident
images after the VERA fixes, using the normal release flags:

| Budget | Current | Remaining |
| --- | --- | --- |
| 6502 resident image | 31,992 bytes, `$8100-$FDF7` | 8 bytes before I/O |
| Z80 resident image | 26,564 bytes, `$8400-$EBC3` | 3,132 raw / 3,072 sector-rounded bytes before `$F800` |
| 6502 COPY image plus BSS end | `$7CBE` | 577 bytes to stack/guard; 65 above the required 512 |
| 6502 MOVE image plus BSS end | `$7CE1` | 542 bytes to stack/guard; 30 above the required 512 |

The COPY/MOVE margin fell by 14 bytes during app VERA transport hardening. These
apps still have no cancellation checkpoints. The earlier cancellation prototype
left only 382 bytes in COPY and was removed. Do not relax the 512-byte guard.
These map gaps are static reserves, not measured worst-case stack high-water marks.

## Largest Linked 6502 Modules

Image contributions below sum CODE, RODATA and DATA for each project module;
they exclude runtime-library helpers and BSS. They identify review targets,
not guaranteed recoverable space.

| Module | Resident image bytes | COPY image bytes |
| --- | ---: | ---: |
| `fat_read.c` | 6,999 | 6,999 |
| `os_services.c` | 5,418 | — |
| `memory_control.c` | 3,240 | — |
| `console.c` | 2,749 | — |
| `commands.c` | 2,731 | — |
| `driver_vera_text.c` | 2,396 | — |
| `driver_vera_sd.c` | 2,251 | 2,251 |
| `copy.c` | — | 2,200 |
| `fat_write_common.c` | — | 1,910 |

## First Experiments, In Order

1. Review COPY/MOVE buffer lifetimes. `fat_read.c` owns a 512-byte mount buffer
   and a separate 512-byte FAT buffer; `fat_copy.c` owns another 512-byte transfer
   buffer. Mount scratch and transfer data appear to have disjoint lifetimes,
   including the final `fat_init()` before directory-entry creation. Prove that
   across success, overwrite, source reads through the resident OS, and failure
   cleanup before trying an app-local union/workspace. Do not alias the active
   FAT buffer with transfer data: cluster allocation modifies it during copying.
   A successful mount/transfer overlay could reclaim roughly one sector of BSS;
   measure both CPUs and keep the workspace private to the FAT implementation.
2. Split `fat_read.c` along existing responsibilities so linkers can omit unused
   file-reading, directory-iteration or boot-sector-list code from mutation apps.
   COPY already reads source bytes through the resident handle API but links the
   entire 6,999-byte module for mount/path/cluster helpers. Keep public C APIs and
   FAT behavior stable. This can reduce app code without adding resident vectors;
   resident savings are a separate measurement because the OS uses more features.
3. Review resident `os_services.c`, FAT/path work and console/command helpers for
   repeated parsing, redundant conversions, and unnecessary live buffers. Measure
   one C change at a time on both CPUs. Keep graphics, BASIC and editor policy
   app-linked; moving another feature into an almost-full resident image is not
   a memory cleanup.
4. Once COPY/MOVE have a useful reserve, reintroduce cancellation at safe file
   boundaries first. Specify destination/FAT-chain cleanup and source preservation
   before attempting cancellation within a file. Do not claim rollback.

Use an initial working target of at least 512 bytes of 6502 resident reserve and
at least 1,024 bytes before the COPY/MOVE stack boundary. These are proposed
engineering targets for the next pass, not changes to the current build gates.
Keep the first recovered space in reserve until upcoming feature slices are sized.

## Verification And Scope

- Record before/after image, BSS and map margins for both CPUs; normal builds
  must regenerate SD output and `make validate` must pass.
- Buffer/link changes need FAT mount/read/copy coverage: empty and multi-cluster
  files, nested paths, overwrite, disk-full and read/write failures, plus hardware
  smoke tests. Existing input/game tests do not validate FAT mutation behavior.
- Keep the accepted Ctrl-C and VERA regression tests. They build host-side test
  binaries only and contribute no bytes to shipped ROM, SYSTEM or COM images.
- The earlier 6502 banked-resource loading stall and Z80 DATA0 read-increment
  behavior remain separate investigations. GAME's flat streaming and explicit
  reads work around them; they do not prove those underlying paths repaired.
- Large BASIC/editor executables may eventually need overlays or a new loader
  contract. Data banking alone does not enlarge executable address space. Decide
  that from measured feature slices after this focused pass, not a broad rewrite.
