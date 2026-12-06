# Memory Review After Ctrl-C

Archived accepted memory-recovery measurements. Sizes and stack margins below identify their original builds; use [the current memory layout](../../MEMORY_LAYOUT.md) for current reservations. Ongoing performance and memory work remains in [the backlog](../../NEXT_WORK.md).

Accepted follow-up, 2026-12-01: [6502 resident bank-copy measurements](../../basic/completed/BANK_COPY_6502.md)
record a C-only loop optimization: 10–13% fewer warm BASIC language cycles and
42 fewer resident code bytes. SYSTEM.BIN is 31,832 bytes, leaving 168 code
bytes free; low/HIGHBSS, the 16-byte buffer and all reservations are unchanged.
All 63 frozen 6502 guests and both CPU bank probes pass; sampled C-stack margin
remains 145 bytes. The user reports all supplied 6502 hardware checks pass
(2026-12-01). The Z80 kernel is unchanged.

Earlier follow-up, 2026-11-30: [INPUT_STACK_PERFORMANCE.md](../../basic/completed/INPUT_STACK_PERFORMANCE.md)
records C-only input/bank-loop and BASIC stack improvements. The focused Z80
minimum margin is now 63 bytes; the earlier measurements below remain baseline
evidence. Bank, fixed-workspace and stack reservations are unchanged. A larger
bank-buffer trial was rejected by the existing workspace gate.

Status: first memory-recovery pass accepted, 2026-11-15. Host builds/tests pass,
and the user reports a shortened version of most suggested smoke checks works on
both physical CPUs. This is basic hardware acceptance, not a claim that the full
manual matrix or every failure case was exercised on hardware.

## File-Boundary Cancellation Follow-up (2026-11-16)

COPY/MOVE now opt into Ctrl-C before dispatch, during wildcard scanning, before
selected files and after command completion. The current file/overwrite unit
finishes first; MOVE completes source deletion before polling. Completed files
remain committed and unstarted files are unchanged. No FAT code, resident size,
ABI or build guard changed in this follow-up.

| Budget | After memory recovery | With cancellation/iterator fix |
| --- | ---: | ---: |
| 6502 COPY image | 18,061 bytes | 18,279 bytes |
| 6502 MOVE image | 18,096 bytes | 18,313 bytes |
| 6502 COPY map reserve | 1,820 bytes | 1,601 bytes |
| 6502 MOVE map reserve | 1,785 bytes | 1,567 bytes |
| Z80 COPY image | 15,832 bytes | 16,120 bytes |
| Z80 MOVE image | 15,868 bytes | 16,156 bytes |

The control latch adds one BSS byte per app. Both 6502 apps remain above the
1,024-byte working target and 512-byte required gate; resident free space stays
734 bytes on 6502 and 3,781 raw/3,584 rounded bytes on Z80.
Wildcard operations also avoid re-opening each destination path, which previously
invalidated the source iterator. Single-file directory resolution remains.

Both app builds and all memory guards pass. `make test_control` runs 13 scenarios
per command under each CPU compiler, checking cancellation timing, overwrite and
MOVE ordering, output/source preservation, errors and directory closure. The user
confirms file-boundary cancellation on both physical CPUs: the current file is
copied/moved before the abort message appears, as designed.

## First-Pass Results

Release builds use the same CPU flags, origins, ABI and memory guards as before.

| Budget | Before | After | Improvement |
| --- | ---: | ---: | ---: |
| 6502 resident image | 31,992 bytes | 31,266 bytes | 726 bytes smaller |
| 6502 resident free space | 8 bytes | 734 bytes | +726 bytes |
| Z80 resident image | 26,564 bytes | 25,915 bytes | 649 bytes smaller |
| Z80 resident sector-rounded room | 3,072 bytes | 3,584 bytes | +512 bytes |
| 6502 COPY image | 18,792 bytes | 18,061 bytes | 731 bytes smaller |
| 6502 MOVE image | 18,827 bytes | 18,096 bytes | 731 bytes smaller |
| COPY/MOVE transfer BSS, each CPU | 512 bytes | 0 additional bytes | 512 bytes reclaimed per app |
| 6502 COPY map reserve | 577 bytes | 1,820 bytes | +1,243 bytes |
| 6502 MOVE map reserve | 542 bytes | 1,785 bytes | +1,243 bytes |
| Z80 COPY image | 16,482 bytes | 15,832 bytes | 650 bytes smaller |
| Z80 MOVE image | 16,518 bytes | 15,868 bytes | 650 bytes smaller |

Other FAT mutation apps and LABEL each lose 726 image bytes on 6502 and 649 on
Z80. Z80 raw resident room is now 3,781 bytes. COPY/MOVE BSS window use drops
512 bytes each; the Z80 COPY tail moves from `$7E7C` to `$7C7C`.
6502 ECHO is now the tightest app, with 1,282 bytes to the stack boundary.
`make size` and normal 6502 builds report the five tightest app reserves.

Two C changes recover the space:

- `fat_legacy_lookup.c` now owns the existing root/single-directory lookup loops.
  Only ROM links them in normal builds; resident and mutation paths use
  `fat_find_path`/`fat_find_in_location`. Bodies and public signatures are retained,
  and the shared 8.3 decoder remains an internal C helper. No resident service or
  ABI vector was removed.
- App-local copying reuses `boot_sector` as transfer scratch between mounts.
  The final remount occurs after all source bytes have been written. Allocation,
  directory updates and cleanup still use the separate `fat_buffer`; the source
  OS handle retains its own resident context. LABEL/media helpers are not called
  while transfer bytes are live.

The new data-write failure test also exposed an existing copy error-reporting
bug. Chain cleanup overwrote `fat_work_status`, allowing a failed write to report
success. The original failure is now saved before cleanup; the fix also slightly
reduces copy code under both compilers.

`make 6502`, `make z80`, their memory guards, `make test_fat` and `make test_control`
pass. The 12 FAT scenarios run with both production C compilers and exercise real
FAT code over fake disks/OS callbacks. See [the test notes](../../../tests/fat/README.md)
for coverage and limitations. Existing stage-zero images and non-FAT app binaries
are byte-identical to the baseline. SD output is regenerated by the normal builds.

Hardware acceptance on both boards: boot the refreshed SD tree, list root/nested
directories, read an existing file, then copy a multi-cluster file into a scratch
directory, overwrite that scratch copy and move it to another scratch filename.
Check data, source preservation, timestamps and subsequent SD access. Existing
ROM behavior and ABI are preserved; this refactor does not require reflashing ROM.

The user reports shortened hardware smoke tests pass on both CPUs. The longer
sequence above remains optional regression coverage. Keep the recovered reserve;
COPY/MOVE cancellation was added in the separately measured follow-up above.
With basic hardware confirmation complete, decide whether to split more FAT responsibilities or reduce
resident parsing/console duplication. The initial 512-byte resident and 1,024-byte
COPY/MOVE reserve targets are met without changing the build gates.

## Pre-Refactor Baseline

Measured from `output/6502/sys.map`, `COPY.map`, `MOVE.map` and both resident
images after the VERA fixes, using the normal release flags:

| Budget | Current | Remaining |
| --- | --- | --- |
| 6502 resident image | 31,992 bytes, `$8100-$FDF7` | 8 bytes before I/O |
| Z80 resident image | 26,564 bytes, `$8400-$EBC3` | 3,132 raw / 3,072 sector-rounded bytes before `$F800` |
| 6502 COPY image plus BSS end | `$7CBE` | 577 bytes to stack/guard; 65 above the required 512 |
| 6502 MOVE image plus BSS end | `$7CE1` | 542 bytes to stack/guard; 30 above the required 512 |

The COPY/MOVE margin fell by 14 bytes during app VERA transport hardening. At that
checkpoint neither app had cancellation checks. The earlier cancellation prototype
left only 382 bytes in COPY and was removed. Do not relax the 512-byte guard.
These map gaps are static reserves, not measured worst-case stack high-water marks.

## Largest Linked 6502 Modules Before This Pass

Image contributions below sum CODE, RODATA and DATA for each project module;
they exclude runtime-library helpers and BSS. They identify review targets,
not guaranteed recoverable space.

| Module | Resident image bytes | COPY image bytes |
| --- | ---: | ---: |
| `fat_read.c` | 6,999 | 6,999 |
| `os_services.c` | 5,418 | n/a |
| `memory_control.c` | 3,240 | n/a |
| `console.c` | 2,749 | n/a |
| `commands.c` | 2,731 | n/a |
| `driver_vera_text.c` | 2,396 | n/a |
| `driver_vera_sd.c` | 2,251 | 2,251 |
| `copy.c` | n/a | 2,200 |
| `fat_write_common.c` | n/a | 1,910 |

## Remaining Work

1. Basic memory-refactor and COPY/MOVE cancellation hardware checks are accepted.
   Keep the recovered reserve while selecting the next measured feature;
   mid-file cancellation still needs specified FAT-chain cleanup.
2. Split additional file-reading/directory-iteration responsibilities only when
   measured app slices justify it. COPY still links substantial FAT read code
   for mount/path/cluster helpers even though its source reader is resident.
3. Review resident `os_services.c`, FAT/path work and console/command helpers for
   repeated parsing, conversions and unnecessary live buffers. Measure one C
   change on both CPUs at a time. Keep graphics, BASIC and editor policy app-linked.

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

## BASIC performance and memory candidate (2026-11-29)

The initial integer release checklist is committed as 890fc17. This subsequent
performance candidate uses private BASIC format 13, preserving the shared
version-12 FWRITE/VI ABI and OS ABI 0x002E. The user reports this candidate works on both physical systems (2026-11-29). Z80 BASIC remains subjectively slower; no hardware timing ratio or CPU/compiler/bus cause has been established.

One 80-byte fixed command buffer was redundant with the execution-line buffer.
They now share storage. Numbered edits preserve their submitted record in idle
value scratch while scanning existing lines; SAVE keeps its deferred filename
in fixed text; file arguments are copied after interpreter initialization.
Bank/source/code transfers grow from 64 to 96 bytes, using 32 of the recovered
bytes. Net fixed BSS savings are 48 bytes per CPU, with all capacities retained.
The scratch array moves after hot execution fields to avoid expensive long
field offsets. Packing 16-byte module descriptors to 14 was rejected: the 6502
frontend grew by 54 bytes because indexing code outweighed the 12 data bytes saved.

| Budget | Before | Candidate |
| --- | --- | --- |
| 6502 frontend payload/BSS | 4184/680 | 4208/632 |
| 6502 fixed-region free bytes | 0 | 24 |
| Z80 frontend payload/BSS | 3658/686 | 3679/638 |
| Z80 fixed-region free bytes | 520 | 547 |
| Source/string limits | 32767/255 bytes | unchanged |
| Peak banks/catalog slots | 14/4 | unchanged |

Engine/I/O snapshots now survive non-editing submissions, including RUN, NEW,
assignments and SAVE. Numbered edits (including leading whitespace) and LOAD
invalidate them before staging can overwrite their slots. Adjacent device
statements stay in BASICDEV when their arguments need no preparation; function
or string operands return to the normal engine/value path. Checkpoints and
ELSE/colon boundaries remain respected. Both changes reduce full code copies.

### Before/after timing

Simulated 10 MHz guest cycles with unchanged emulator devices; not physical
elapsed-time claims. Reproduce with scripts/profile_basic.ps1 -IncludeDevice.
Baseline snapshots/CSV are under output/tests/basic/performance/before-memory;
after-memory and memory-release CSV/logs record this candidate. First RUN includes
cold module work. The device workload performs two iterations of four drawing
statements and is measured both cold and on a second RUN.

| CPU | Workload | Before Mcycles | After Mcycles | Cycle change | SD reads before/after |
| --- | --- | ---: | ---: | ---: | ---: |
| 6502 | scalar | 49.317 | 45.766 | -7.2% | 124/124 |
| 6502 | array | 60.667 | 57.166 | -5.8% | 122/122 |
| 6502 | string | 45.566 | 42.427 | -6.9% | 62/62 |
| 6502 | functions | 37.410 | 34.292 | -8.3% | 62/62 |
| 6502 | print | 8.302 | 5.525 | -33.4% | 0/0 |
| z80 | scalar | 157.795 | 152.568 | -3.3% | 866/866 |
| z80 | array | 168.596 | 157.170 | -6.8% | 782/782 |
| z80 | string | 116.945 | 103.655 | -11.4% | 433/433 |
| z80 | functions | 102.087 | 92.615 | -9.3% | 433/433 |
| z80 | print | 11.955 | 7.720 | -35.4% | 0/0 |
| 6502 | device_cold | 95.867 | 72.116 | -24.8% | 120/122 |
| 6502 | device_warm | 78.416 | 36.716 | -53.2% | 62/0 |
| z80 | device_cold | 239.794 | 194.246 | -19.0% | 809/809 |
| z80 | device_warm | 178.794 | 62.953 | -64.8% | 433/0 |

### Sampled stack evidence

Read-only instruction-boundary tracing adds no guest canaries, instructions or
emulator/device changes. Enable JRE8BOS_BASIC_STACK=1 and run the stack-stress,
memory-context or device-batch guest cases. The stress case includes nested
logical calls/loops, deep numeric expressions, strings/arrays, INPUT, LOAD/SAVE,
graphics/errors and cancellation. These are representative samples, not a proof
of worst-case use for every accepted expression or I/O path. The later
[release sweep](../../basic/completed/BASIC_RELEASE_EVIDENCE.md#observed-stack-limits) expands coverage:
function/depth cases reach 382 bytes of 6502 C stack and Z80 minimum SP `$801A`, leaving
130 and 26 bytes respectively. Use those broader maxima for current planning.

| CPU | Observed stress use | Remaining reserved space |
| --- | --- | --- |
| 6502 C software stack | 279 bytes below $7F00 | 233 bytes above $7D00 |
| 6502 CPU stack | 74 bytes including inherited calls; 48 additional bytes | 182 bytes of page one |
| Z80 shared CPU stack | Minimum SP $810C; 458 bytes below entry SP $82D6 | 268 bytes above $8000 |

The Z80 runtime uses its existing $8000..$83FF system stack; the common 512-byte
app build gate is not a measurement of that stack. The 6502 tracer samples c_sp
at calls/returns/stack accesses to avoid mistaking paired-byte pointer updates
for real allocation. Current linker layouts place c_sp at zero-page $00.

### Compression experiment

scripts/measure_basic_compression.ps1 tests a portable PackBits-style RLE against
flat memcpy on the actual engine payload, checking a complete round trip on
sim65 and Z80 ticks. Costs exclude SD, bank mapping and production decoder space;
6502 counter reads and Z80 phase markers have small measurement overheads.
It needs the installed sim65 counter API (sim65.h). The test-only codec is not
linked into production.

| CPU | Raw / packed bytes | Flat copy cycles | Encode cycles | Decode cycles |
| --- | ---: | ---: | ---: | ---: |
| 6502 | 14522 / 14636 | 225166 | 5078699 | 381027 |
| Z80 | 12599 / 12656 | 264673 | 7232309 | 379055 |

RLE enlarges these images and adds decode work, so it is not adopted. This does
not rule out LZ-family codecs; their ratio, streamed bank costs, code/scratch
requirements and input latency need separate measurements before adoption.

### Validation and handoff

Both CPU builds retain the production stack/region gates. Simulator/native
language fixtures, device batching/fallback/cancellation tests, command editing/
SAVE/LOAD/file-mode tests, bank-boundary flow/I/O, strings, CRC-valid old-version
rejection and shared VI/writer compatibility are covered by the candidate checks.
Old BASIC modules are rejected even with valid CRCs. The former I/O-fault fixture
incorrectly assumed LIST lived in the engine; it now expects LIST's file error
and proves source preservation through SAVE plus the independent TYPE command.

Deploy the complete matching eight-file BASIC package. VI files and FWRITE are
byte-identical to their previous staged versions. Refresh managed emulator
images after staging. Physical smoke is accepted on both systems; audible PSG acceptance remains open;
see tests/basic/README.md and BASIC_RELEASE_CHECKLIST.md. Performance and memory
work continues beyond this measured candidate.

The release sweep also found stale buffered characters after INPUT cancellation.
Its frontend-only fix adds six code bytes on each CPU, no BSS: current frontend
reserve is 18 bytes on 6502 and 541 on Z80. Overlays and reservations are unchanged;
see the separate follow-up manifest and validation in BASIC_RELEASE_EVIDENCE.md.

## Retention follow-up, format 14 (2026-11-30)

See [input/stack measurements](../../basic/completed/INPUT_STACK_PERFORMANCE.md) for the 2047-event
6502 ring, writer-compatible 64/96-byte bounce buffers and bounded capture during
transfers/POLL. Peak banks/catalog slots and stack reservations are unchanged.
Loader/cache scratch shares an existing reservation; the fixed frontend retains
2/598 bytes on 6502/Z80. The OS file cursor reuses private handle bytes without
BSS growth. SYSTEM.BIN becomes 31,874/26,671 bytes, leaving 126 bytes of 6502
resident code reserve. All 126 frozen guests pass; both staged packages/images are updated. Hardware
acceptance remains separate. The full sweep observes 145/66 bytes of remaining
6502/Z80 C/system stack respectively; these are sampled margins, not a proof.

## Sector-aligned loader (2026-11-30)

The [aligned-reader follow-up](../../basic/completed/OVERLAY_READ_PERFORMANCE.md) recovers 26 bytes
of 6502 fixed code while aligning payload reads. Fixed frontend reserve becomes
28/581 bytes on 6502/Z80, with unchanged BSS and all existing memory limits.
Cold workloads improve 15–26%/17–31%; warm bank-copy costs remain separate.
Both compiler fixtures, all 126 frozen guests and memory gates pass. Both SD
packages/images are updated. The user confirms the supplied hardware checks
pass on both CPUs (2026-12-01). Preserve the accepted baseline manifest as
historical evidence; ongoing warm-copy optimization remains separate.
