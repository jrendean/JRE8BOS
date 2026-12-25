# Current-system capacity recovery, 2026-12-24

User-selected NEXT_WORK item 9, before provenance and licensing. Cover both
6502 and Z80: boot ROM, stage0, resident services, apps/overlays and their shared
drivers/SDK/runtime. Inspect maintained firmware, host/tools and generated-source
boundaries for relevant duplication too; record dispositions rather than claiming
a new audit of upstream vendor cores. Existing independent oracles and genuine
CPU/bus differences must remain independent.

## Baseline and evidence

Fresh baseline source is recorded in
`output/experiments/capacity-20261224/baseline-source.json`. Both full native
builds run sequentially with unchanged flags and custom OUTDIR
`output/experiments/capacity-20261224/baseline`; source is frozen during those
builds. They do not replace the accepted production SD folders. Build logs and
per-CPU receipts are under `output/logs/capacity-20261224/`.

The existing inventory/clone finder runs with its own output directory at
`output/experiments/capacity-20261224/source-audit/`. Matches are candidates,
not evidence that contracts or costs permit merging. The preceding completed
audit and accepted optimization reports remain reference evidence.

Starting accepted constraints: 6502 SYSTEM has three bytes of image headroom,
EDIT's fixed frontend five bytes and ELIB four bytes in their existing regions.
Fresh measurements must cover all images and distinguish payload, initialized
data, BSS, stack reserve and bank ownership. Report net costs and critical-region
headroom, including any deliberate trade between code, BSS and stack.

## Execution gates

1. Finish fresh both-CPU builds and inventory linked module/region costs.
2. Review duplication, dead state/wrappers, accidental link dependencies,
   repeated copies and width/lifetime choices. Prioritize exhausted resident
   and editor regions, then other apps/overlays and shared backing services.
3. Implement bounded, measured batches. Compare shared C and optional native
   candidates where justified; retain only demonstrated improvements with
   explicit behavior, placement, stack/bank and timing limits.
4. Run targeted checks per batch and commit coherent code/evidence changes.
   Parallelize only isolated guest jobs; keep shared compiler writers serialized.
5. Finish the complete applicable acceptance sequence once the selected code
   work is stable. Stage one coherent update and scope physical checks to changed
   files/behavior; do not reopen accepted UI/emulator investigations.

Native assembly is authorized by the user for measured performance/memory needs
in this pass. Public interfaces remain C and CPU-specific mechanisms stay behind
them. No new processor, IRQ wiring, license policy or unrelated feature is
introduced merely to obtain a smaller size report. Memory-boundary enlargement
is not counted as reclaimed capacity.

## Candidate/result ledger

Both fresh full builds and their memory validation passed at `6c42c78` with
the installed cc65/z88dk flags unchanged. System images reproduce the accepted
31997/26949-byte sizes (6502/Z80).

The [baseline CSV](CAPACITY_BASELINE_20261224.csv) inventories all 128 current
COMs, overlays, resident/stage images and ROMs. Reproduce it with
`scripts/validation/report_capacity.ps1 -OutDir <build-root> -CsvPath <report.csv>` after
the normal strict memory gate. For a reused output tree, pass `-AppComs` with
the declared whitespace-separated COM list to exclude old optional probes;
the report fails if a selected COM is missing. The reporter and validator share read-only map
decoders in `scripts/common/build_maps.ps1`; a missing map remains an error. The
existing human size report uses the same cc65 segment reader.

CSV overlay image sizes exclude their 20-byte file headers. Code/RO/data fields
are linker section categories, not disassembly: e.g. Z80 code_font contains font
bytes. Payload also includes alignment, special sections and ROM padding. BSS
and image limits are separate; high BSS is not added to resident image room.
RAYENG's aligned RC_COLUMN is included in its contiguous cleared BSS span.
Ordinary Z80 apps have code before `$7800`, BSS before `$8000`; 6502 apps retain
the minimum 512-byte stack margin below `$7F00` by ending before `$7D00`.
Editor/BASIC/settings frontends stay below `$4000`, main overlays below `$7D00`,
auxiliary overlays below `$2600`. Stage handoff lists, OS pages and bank-control
ownership retain the existing strict gates. ROM burn files are padded 32768-byte
devices; zero image headroom in this CSV is not a claim that ROM code fills them.

### Resident console and string primitives

Keep the four 96-byte history slots, 96-byte draft, input/event contracts and
cursor image. Reuse resident `sys_strcmp`, `sys_strlen` and already-linked
`memcpy` instead of private console loops. Generate the same four solid cursor
bytes instead of keeping a 32-byte bitmap. This is SYSTEM-only; ROM is unchanged.

The 6502 build selects original native implementations of three `sys_util.h`
contracts: strcmp, strchr and strlen. Rightmost argument uses cc65 A/X, other
pointer uses the callee-cleaned C stack. Only caller-clobbered runtime zero page
is used; no new BSS, writable code, banks, interrupt changes or persistent state.
The portable C implementations remain for Z80 and reference builds. strcmp
preserves the exact -255..255 difference, strchr includes the terminator and
high-bit chars, and length/pointer arithmetic crosses pages with 16-bit results.
These routines are project-written from the existing C contracts, not imported
library source. Public vector signatures/offsets and compiler flags are unchanged.

| Image | Before | After | Reclaimed | Image headroom after |
| --- | ---: | ---: | ---: | ---: |
| 6502 SYSTEM | 31997 | 31727 | 270 | 273 |
| Z80 SYSTEM | 26949 | 26841 | 108 | 2855 |

Z80 resident limit is `$F800-$8400=29696`: 26841 rounds to 27136,
leaving 2560 bytes of sector-rounded reserve. The image headroom is 2855;
the rounded reserve is deliberately reported separately.

Both original-C and replacement console fixtures pass on sim65 and Z80 ticks:
insertion/backspace, history eviction/duplicate suppression, prefix changes,
draft/cursor restoration, truncated recall/canaries and exact one-time sprite
bytes. Both string versions pass all 65536 byte-pair exact differences,
page-spanning equal/different/search/length cases, NUL/high-byte search,
repeated-call stack cleanup and retained copy/wildcard behavior. Recipes are in
`scripts/test/test_control.ps1`; baseline runs omit `JRE8BOS_NATIVE_STRINGS` and the
native source. Receipts/logs are under `output/logs/capacity-20261224/`.

### Editor capacity

Copy the three adjacent position fields and four adjacent flags through already
linked memcpy, with compile-time checks on both layouts. Gap/fault, path, undo,
slot and cache lifetimes remain explicit; no private structure/API change.
ELIB LOAD reuses the existing `$4000-$41FF` flat scratch while row painting,
dialogs and the completed overlay loader are inactive. Input checkpoints only
queue events. Its full 512-byte sector read stays separate from the frontend's
64-byte bank-transfer scratch; no extra reads or smaller buffers are introduced.
Portable linked tests retain an actual array to avoid their image address range.

The 6502 synchronous restore adapter uses six bytes of static counters instead
of C-stack indexing. It cannot reenter through OS bank reads. A forward/decrement
loop trial grew Z80 EDIT.COM by 13 bytes and was rejected; its original loop and
automatic counters remain. No window or stack/bank ownership limit changes.

| Image | Before image/BSS | After image/BSS | Net space reclaimed |
| --- | ---: | ---: | ---: |
| 6502 ELIB | 14428 / 672 | 14238 / 160 | 702 |
| Z80 ELIB | 11963 / 512 | 11715 / 0 | 760 |
| 6502 EDIT.COM | 4233 / 626 | 4216 / 632 | 11 |
| 6502 VI.COM | 3953 / 626 | 3936 / 632 | 11 |
| Z80 EDIT.COM | 3096 / 615 | 3096 / 615 | 0 |
| Z80 VI.COM | 2734 / 615 | 2734 / 615 | 0 |

6502 EDIT frontend headroom grows 5 to 16 bytes; ELIB grows 4 to 706.
UI/VI/dialog/picker/writer payloads stay byte-identical. ELIB code-cache demand
falls 190/248 bytes (6502/Z80), but allocated bank counts remain unchanged.
Reusing reserved flat scratch does not count as another 512 bytes of new memory.

Both-compiler VI model/lifecycle checks pass, including strengthened round trips
of positions, object IDs, all copied flags, fault and path. Ten isolated native
guest workflows pass, five per CPU: VI normal/catalog/extended and EDIT normal/
cwd-paths. They cover capacity/error handling, cached library/UI swaps, two
buffers, nonroot load/save, long canonical paths and restored shell ownership.
Changed code has no redraw, UI-control or input policy change. Full final
acceptance and the scoped deployment handoff follow the remaining capacity batch.

### FAT lifetime and link-profile recovery

ROM and resident builds decode the BPB completely before using FAT/directory/
file work. They do not link `fat_media` or `fat_copy`, whose boot-sector contents
have a longer lifetime. Alias their mount sector to the existing FAT work sector.
This removes 512 bytes from 6502 resident HIGHBSS (1536 to 1024), leaving 512
bytes in its unchanged `$2600-$2BFF` region, and removes 512 BSS bytes from each
ROM (1670 to 1158). Z80 resident had no second allocation; its old `$4000` mount
scratch becomes an ordinary low workspace use instead. No extra I/O is needed.
The identical resident-only ASCII uppercase function now shares the exported
`sys_ascii_upper_char`; independent ROM/app implementations remain link-local.
Combined SYSTEM image sizes are 31695/26824 (6502/Z80): 302/125 bytes reclaimed
from baseline, image headroom 305/2872; Z80 rounded reserve stays 2560 bytes.

Both-compiler resident and ROM mount-profile fixtures pass superfloppy mount,
file/partial reads, iteration, remount, invalid-first/valid-second MBR fallback,
invalid signature and ROM sector-list bounds. They use a dedicated read-only
scenario: the existing COPY fixture keeps its separate live transfer buffer and
cannot represent a ROM/resident link profile. The original app-copy/label tests
remain separate and run at final acceptance.

Seven utilities (TOUCH, DEL, REN, ECHO, MKDIR, RMDIR, ATTRIB) call resident file/
iterator services and only need their private FAT mutations. Select the existing
`FAT_MUTATION_ONLY` profile, already used by FWRITE. Fresh trials remove 1872
image bytes per utility on 6502 and 1635 on Z80, plus 524 BSS bytes on each CPU.
Final byte identities are recorded by the final inventory. COPY/MOVE and LABEL
retain independent storage and readers. Share the identical Make I/O source
list while preserving order and optional operations; MOVE reuses COPY's source
list. Remove the duplicate APP_FAT_RANGE_SRCS definition. No global flags or
unrelated app features change. Native utility guest checks and final full native
build/acceptance are in progress.

### Duplication dispositions and retained boundaries

The [24 candidate dispositions](CAPACITY_DUPLICATION_20261224.csv) cover every
group in this pass's normalized ten-line scan. Retain independent test oracles,
root-vs-cluster traversal, optional read/write link units, publication/error
policies, historical benchmark readers, CPU-specific hardware setup and linker
lifetimes. Those textual matches do not justify adding hot-path callbacks or
unused commands to constrained images. This review also found and consolidated
the shorter semantic duplicates described above, which the window scan misses.
The final frozen-source rescan still has the same 24 file groups (line numbers
move after the changes); no new clone group is left undisposed. The shared map
decoders pass the complete baseline memory validation for both CPUs and all
43 COMs per CPU, including overlay CRC and placement gates.

BASIC/RAYCAST/BRICKRUN/media kernels, firmware protocols and vendor emulator
internals retain their preceding accepted optimization/audit evidence; the new
inventory records their current linked costs. Their already-optimized native
kernels and optional units remain. This is a bounded current-system capacity
pass, not a claim of a fresh instruction-by-instruction audit of every dependency.
Some BASIC/game/UI regions still have small margins: new features must use the
same size/stack gates and earn any further placement change. No capacity is
claimed by dropping functionality, reducing document/history limits, moving a
guard, merging an independent reference or recounting already reserved banks.

## Final build and staged handoff

The production `make 6502_build` and `make z80_build` both pass, including all
normal memory/CRC/ABI gates. Program-source changes are committed through
`41896d6`; later reporting/provenance preparation changes no guest instructions.
The [final 128-image inventory](CAPACITY_FINAL_20261224.csv) and
[delta](CAPACITY_DELTA_20261224.csv) identify 24 changed images, 12 per CPU;
the other 104 are byte-identical to the fresh baseline. Old optional RAYBENCH
probes in the reused output tree are excluded from this default-build comparison.
Stage0, BASIC, games, media, writer, UI/dialog and picker binaries remain
unchanged. Z80 editor COM sizes are unchanged but their exact ELIB metadata is
updated, so deploy them with the new library.

The [update manifest](CAPACITY_UPDATE_20261224.csv) records byte counts, CRC32
and SHA256 for 22 changed SD files (11 per CPU) and two separate ROM programmer
images. `scripts/validation/report_capacity_update.ps1` regenerates it from the baseline/
final inventories and refuses a changed build or mismatching staged SD copy.
It reuses the established CRC32 helper; it does not hexdump or deploy files.
The ordinary CPU-specific `output/sd` folders contain the verified new files.
Keep each CPU's EDIT.COM, VI.COM and ELIB.OVL together.

Software acceptance is complete: the full `make test` sequence, additional
compiler-path/SIEVE/VERADUMP/VERA-compatibility/surface gates, both editor/picker
models, all 32 emulator host checks, 12 system guest workflows, 38 editor
workflows, six browser workflows and both CRC32 guest groups pass. CRC32 covers
the published check value, a 70000-byte file, empty files and missing-file errors.
Compiler jobs stayed serial; independent CPU guest groups used private
executables/images. All 128 image hashes and 22 staged SD copies remain fixed.
Receipts/counts/freeze result: `output/logs/capacity-20261224/final-acceptance.json`.

The source-header tool's dry-run/stale-input/BOM/comment/license-expression
checks pass separately and are now included in `test_tools` for future runs.
The only later production C edit updates the palette attribution comment; its
comment-stripped source is identical. Fresh pinned VERA data establishes an
MIT source for all 512 existing palette bytes, with the exact notice retained;
asset/provenance checks pass. No firmware/display bytes change and no unrelated
suite is restarted for comments/notices. [Palette evidence](../audit/PALETTE_PROVENANCE_20261224.md).

The verified local bundle is `output/tools/capacity-recovery-20261224.zip`, with
separate CPU card folders and CPU ROM programmer images. It is a hardware
handoff, not a new public distribution or blanket licensing-clearance claim.

The original hardware handoff requested CRC validation of the 11
changed card files per board, boot/shell utility checks and two-buffer load/
save/switch checks in EDIT/VI. Existing mouse/redraw/inversion acceptance stays
closed; preserve wheel preferences. The new ROMs separately need programming
and a scoped boot/read check to claim their physical acceptance. Updating SD
files alone does not replace a board's ROM. No VERA firmware/jumper change is
involved. The subsequent [serial-upload physical follow-up](../tools/SD_UPLOAD_PHYSICAL_20261224.md)
records passing SD functional checks on both boards: deployment CRCs, scoped utility checks
and multi-sector two-buffer VI/EDIT saves all pass. It also records the shared
writer correction and an initial Z80 SD I/O error that did not recur in three
maximum-size retries, followed by a console stall during cleanup command entry
that keeps a shared Z80 stability follow-up open. All corrected files were installed over serial. The
separate CPU ROM programming/visual check remains pending; the original bundle
above is historical and the current bundle is `output/tools/sd-upload-20261224.zip`.
The owner-approved GPLv3-only
root/subfolder policy is applied, retaining component terms in [COPYRIGHT](../../COPYRIGHT.md).
The subsequent [provenance closure](../audit/PROVENANCE_CLOSURE_20261224.md) replaces
the ROM font without increasing its footprint; its new ROM identities supersede
the ROM entries in this earlier capacity snapshot. The font replacement itself
does not change SD artifacts; later writer changes are recorded in the linked
physical follow-up and current deployment manifest.
