# Input transport and BASIC stack measurements

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

This report records accepted baseline 04aad86. Current staged loader follow-up
measurements, hashes and hardware steps are in
[OVERLAY_READ_PERFORMANCE.md](OVERLAY_READ_PERFORMANCE.md).

2026-11-30 follow-up to the release sweep, starting from `90a4a71`.
The [package manifest](INPUT_STACK_PERFORMANCE_MANIFEST.csv) identifies the
first, format-13 performance pass staged below. The subsequent format-14
retention package was staged and both managed images were refreshed; see the
follow-up manifest and results below.
Audio/PSG development and 6502 audio acceptance are on hold pending parts;
the existing Z80 audio acceptance remains historical evidence.

## Delivered changes

- The 6502 input driver uses direct constant-register MMIO in C. Its delay
  loop explicitly stores each read to a volatile local: cc65 otherwise drops
  a discarded volatile lvalue expression. Clock writes preserve the other
  port-B bits. The public C API and ATtiny protocol are unchanged.
- Bank reads/writes compute bank control once per transfer and advance the
  address between chunks. The existing 16-byte bounce buffer, mapper assembly,
  memory reservations and resident ABI remain unchanged.
- BASIC's conversion window is 32 rather than 64 bytes. VAL still streams and
  reparses longer strings; accepted 255-byte strings and numeric/depth limits
  are unchanged. Z80 allocates a numeric reference descriptor only when parsing
  a reference. cc65 retains its inline form because the extra helper exceeded
  its string-overlay code budget. Both implementations retain the same C API.

## Transport and shared OS performance

Existing emulator, 10 MHz, IRQ inputs disconnected. These are simulated cycles,
not measured physical throughput. The transport fixture now waits for latch
release as well as the 32 data bits, so both comparison runs include a complete
message. It traces 252 clock phases over four packets, requires at least 1,200
cycles per phase and checks preservation of shared GPIO bits. No emulator/device
model or guest instrumentation was added.

| Measurement | Before | After |
| --- | ---: | ---: |
| Warm 6502 packet delivery | 282,000–284,000 cycles | 102,000–104,000 cycles |
| Minimum 6502 clock phase | 3,795 cycles | 1,343 cycles |
| Z80 clock phase, unchanged reader | Not remeasured | 1,229 cycles |
| 6502 SYSTEM.BIN | 31,698 bytes | 31,638 bytes |
| 6502 INPUT.COM | 4,083 bytes | 4,033 bytes |
| Resident HIGHBSS | `$2600..$2BF7` | Unchanged; eight bytes free below `$2C00` |

The OS comparison holds the old BASIC package fixed, changing SYSTEM.BIN only.
Five asserted workloads retain identical SD-read counts:

| 6502 workload | Before Mcycles | After Mcycles | Improvement |
| --- | ---: | ---: | ---: |
| Scalar | 45.766 | 45.316 | 1.0% |
| Array | 57.166 | 55.866 | 2.3% |
| String | 42.428 | 40.916 | 3.6% |
| Functions | 34.292 | 33.313 | 2.9% |
| Warm three-PRINT command | 5.526 | 5.270 | 4.6% |

A 128-byte bounce-buffer trial improved warm PRINT by about 41%, but exceeded
the existing HIGHBSS gate by 104 bytes. It was rejected and reverted. Reclaim
workspace before revisiting it; do not enlarge the reservation to hide overflow.

## Stack and conversion tradeoff

| Observed path | Before | After |
| --- | --- | --- |
| Z80 mixed string-depth error | SP `$801A`, 26 bytes free | SP `$8069`, 105 bytes free |
| Z80 function suite | SP `$803A`, 58 bytes free | SP `$803F`, 63 bytes free |
| 6502 mixed string-depth error | 361 software-stack bytes | 297 bytes |
| 6502 function suite | 382 software-stack bytes | Unchanged; 130 bytes free |

The deepest observed Z80 point in these checks now leaves **63 bytes**, not
105: different workloads reach different paths. These remain representative
samples, not a worst-case proof. Existing stack reservations and the production
512-byte build gate remain unchanged.

Long VAL inputs need more passes with the smaller window. On Z80, the existing
255-byte whitespace conversion command rises from 7.572 to 7.716 Mcycles
(+1.9%); the long signed conversion command rises from 11.422 to 11.553 Mcycles
(+1.1%). Both retain exact results. Z80 module payloads total 69 fewer bytes;
fixed frontend/BSS and bank/catalog capacities are unchanged.

## Original input finding (format 13)

The unchanged `controls-steady` 600-report, 80 Hz assertion still fails on
6502 with an emulated adapter queue overflow. Faster transport does not close
that gate. Queue-full observations occur during cache/bank work; the next
investigation is bounded input servicing and retained-motion coalescing during
module transfers, with code/workspace costs measured before adoption. Preserve
the failing test and compare actual hardware before attributing the remainder
solely to the processor or the emulator. The model does not emulate ATtiny ISR
timing; its clock trace cannot replace a physical check.

Hardware report, 2026-11-30: on the updated 6502, CONTROLS totals and POLLS keep
changing, but INPUT LOSS SAMPLES reaches 1, 2, 3 and then remains 3 in the
four supplied reports (POLLS 2, 4, 6, 8). The user reports normal raw INPUT
events, with minor mouse motion consuming most of the 20-event watch count.
This confirms real BASIC-side loss indications and continued input processing;
it does not identify which queue overflowed or establish physical throughput.
Investigate BASIC buffering/service gaps first, retaining packet validation.
`INPUT WATCH 20` means 20 events, not 20 seconds; frequent small motion reports
are expected. Neither raw-event smoke nor this report closes sustained-rate acceptance.

## Retention follow-up (format 14, automated validation complete)

The [retention candidate manifest](INPUT_RETENTION_MANIFEST.csv) identifies all
eight BASIC files and SYSTEM.BIN per CPU. At baseline acceptance, both staged
SD trees matched all 18 hashes and both managed emulator images were refreshed.

The fixed frontend captures input during file open/header reads, bounded SD
payload reads, CRC checks, exact-length cache stores/restores and each POLL
event read. A retained backlog therefore cannot starve the physical adapter.
6502 retains 2047 events in an 8 KiB ring inside BASIC-A's existing allocation;
Z80 retains its six-byte motion accumulator and 31 other events. POLL drains
at most 2048 events. Capture batches allow eight reads on 6502 and 32 on Z80;
Z80 yields after a character so its larger mouse batch does not flood INKEY.
Ctrl-C stops capture immediately without replaying its ordinary event.
Source/string capacities, 14 banks/four catalog slots and stack limits remain.

BASIC's context adds a fixed transfer-capture callback, requiring all eight
matching format-14 files. The shared FWRITE/VI format remains 12 and resident
ABI remains 0x002E. The bounce buffer stays **at least 64 bytes**: FWRITE's
object reader requires 64, and a new compile-time check enforces that contract.
6502 uses 64 bytes; Z80 retains 96 using its available fixed-memory headroom.
The 6502 loader and cache store share reserved scratch work sequentially;
its checked 20-byte header occupies a separate portion of that reservation.
See ../APP_OVERLAYS.md for exact layout and build measurements.

The first 255-event experiment passed three 200-report bursts but failed a
continuous 600-report run. The larger ring and continued servicing resolve
that 6502 finding: a 3000-report continuous run at 80 Hz, followed by another
400 signed reports and wheel/button/reset checks, passes without loss.
Forced overflow during INPUT reports loss, wraps correctly and recovers fresh
movement and Ctrl-C without reboot. Fresh-motion recovery is tested while INPUT
owns input; the Ready console reader deliberately consumes non-keyboard input.
Original shorter tests remain intact.
The smaller Z80 capture quantum still accumulated backlog between bank copies;
32 reads now passes the warmed and 3000-report tests. Forced overflow and 255-byte INPUT/cancellation also pass on Z80.

The shared OS file reader now keeps a per-open cursor instead of restarting
FAT-chain traversal on every read. Four private filename bytes, unused after
lookup, hold each handle's cursor; resident BSS and public handle ABI do not
grow. The stateless C reader remains available. Tests compare exact bytes and
FAT-sector counts, independent cursors, backward reads, EOF/zero length and
read-error retry on both compilers. All 27 FAT scenarios pass on each CPU.
A newly used Z80 compiler helper exposed an undeclared `code_l` section;
placing it before BSS fixes loading, and the memory validator rejects future
initialized sections after BSS. No new assembly implementation was introduced.

6502 CONTROLS reaches its first banner in 26.015 Mcycles and 120 SD reads,
versus 50.417 Mcycles and 526 reads in the earlier pre-cursor format-14 pass:
about 48% fewer cycles and 77% fewer reads. This is simulated 10 MHz evidence.
The cursor adds 236/217 bytes to 6502/Z80 SYSTEM.BIN; sizes are 31,874/26,671.
6502 resident code retains 126 bytes before I/O, and HIGHBSS still has eight
bytes free. Further growth requires recovery within the existing boundaries.

### Whole-candidate performance tradeoff

These asserted workloads compare the saved pre-follow-up BASIC package with
the earlier input/bank-loop kernel against current BASIC plus the cursor kernel.
Both use simulated 10 MHz. Baseline files are under
`output/tests/input-performance/before`; logs are
`input-retain-baseline-performance.log` and `input-retain-final-performance.log` (6502) / `input-retain-z80-96-checks.log` (Z80).
These are separate from the OS-only and intermediate format-14 comparisons above.

| Workload | 6502 before/after Mcycles | Z80 before/after Mcycles |
| --- | ---: | ---: |
| Scalar RUN | 45.316 / 55.067 | 152.568 / 70.155 |
| Array RUN | 55.866 / 67.066 | 157.170 / 84.255 |
| String RUN | 40.916 / 48.227 | 103.655 / 62.601 |
| Functions RUN | 33.313 / 39.592 | 92.616 / 51.554 |
| Warm three-PRINT command | 5.270 / 5.763 | 7.720 / 7.725 |

Z80 cold cases improve 40–54%; 6502 cold cases cost 18–22% more. Warm PRINT
costs about 9% more on 6502 and stays within 0.1% of baseline on Z80; both retain zero SD reads.
The original 6502 reader used a bulk payload read; the new bounded 512-byte
requests begin after a 20-byte header and therefore straddle sectors, increasing
its SD reads (scalar 124 to 240). The cursor substantially reduces Z80 FAT walks
(scalar 866 to 214 reads), but capture checkpoints still have a cost. Preserve
these regressions as ongoing work. Sector-aligned payload chunks and fixed-code
recovery are the next measured optimization; do not shrink the required 64-byte
writer buffer or relax memory bounds to hide the cost.

Completed checks: both builds/memory guards, 13 simulator plus 13 native language
fixtures, both-compiler media fixtures, all 54 FAT scenarios, control/MMIO/file
boundary checks, and VI model/storage plus both-CPU guests pass. VI/FWRITE
binaries remain byte-identical to the earlier staged package. All 126 frozen
BASIC/SYSTEM guests pass (63 per CPU), including all 70 module-fault checks.
The [per-case results](INPUT_RETENTION_RESULTS.csv) and package hashes retain
the exact candidate. Results include the corrected overflow fixture, which
injects fresh motion during INPUT rather than at the console prompt.
The user confirms all supplied format-14 hardware steps pass on both systems
(2026-11-30): raw input, CONTROLS movement/wheel/buttons/reset/exit, numeric
and depth checks, array SAVE/reload and INPUT Ctrl-C/retry.

### Final candidate evidence

Source is the working-tree follow-up to `90a4a71`, 2026-11-30. Frozen package
copies and logs are under `output/tests/basic/release`:

| CPU | Candidate directory | Final results |
| --- | --- | --- |
| 6502 | `c23933a84357495fa2ae4e0cac6fbcb7` | 63/63 PASS |
| Z80 | `97528f69b01741a0b938e2e214e97d7c` | 63/63 PASS |

Original sweeps used the overflow fixture that could lose its fresh packet to
the Ready console reader. Only that failed case was rerun against the unchanged
frozen packages with the corrected INPUT-owned injection; package hashes were
verified again. All other cases retain their original passes. The release
runner accepts `-Executable` for this explicit fixture update and `-ResumeRoot`
for skipping already passing cases; it snapshots SYSTEM.BIN as well as BASIC.
Final runner logs are `input-retain-final-release-*` and
`input-retain-final-resume-*`; media/language, FAT, control, VI and memory logs
use the same `input-retain-final-*` prefix.

The full sweep's deepest observed 6502 C stack uses 367 bytes, leaving 145;
CPU-stack use reaches 84 bytes including inherited calls. Z80's minimum
observed system-stack margin is 66 bytes above $8000. These representative
samples improve on the original 130/26-byte margins; they are not a formal
worst-case proof. Reservations and the 512-byte app build gate remain unchanged.

## Validation and reproduction

Both BASIC builds and production memory gates pass. Thirteen simulator and
thirteen native language fixtures, both-compiler BASIC device tests and the
control/MMIO/file-boundary suite pass. Focused guests cover nested functions,
depth errors, 255-byte conversions, arrays, stack stress and transport on Z80;
6502 additionally exercises maximum-source save/reload, banked flow, media cleanup
and source/cache context. These first-pass checks predate the retention follow-up above.
VI model/storage fixtures and both-CPU guests pass; 6502 edit/save/reload and
typing checks were repeated against the final SYSTEM.BIN after staging.

Evidence is under `output`: `input-stack-*.log`, `input-final-*.log`,
`input-timing-before.log`, `os-before-performance.log`, `os-final-performance.log`
and `val-before-z80.log` / `val-after-z80.log`. Baseline binaries/maps are retained
under `output/tests/input-performance/before`.

After building the guest harness with `scripts/test/test_basic.ps1 -Guest`, use
`tests/basic/smoke.ps1 -Machine 6502 -Case transport`. Optional `-SystemRoot`
selects a SYSTEM.BIN snapshot organized by CPU; `-BasicRoot` independently
selects the BASIC package. Use `-Case performance` with
`JRE8BOS_BASIC_TIMING=1` for the OS comparison. Set `JRE8BOS_BASIC_STACK=1` and
run `string-depth`, `functions`, `conversions`, `arrays` and `stack-stress` for
stack observations. Run `scripts/validation/validate_memory.ps1` after builds.

## Hardware checks (passed on both CPUs, user report 2026-11-30)

This milestone changed several paths: raw transport/retention, numeric and string helpers, shared FAT cursors, and INPUT cancellation. The checks below belong to those respective changes. For a later patch, select only the affected path; do not inherit this whole five-step checklist.

1. On each CPU, copy SYSTEM.BIN from its staged SD tree to the SD root and all
   eight matching BASIC files from `output/sd/<cpu>/OS` into OS. Update 6502
   INPUT.COM from UTILS as well. Reboot. No ROM or ATtiny flash is required.
2. Run `INPUT WATCH 20`, moving the mouse, clicking, scrolling and typing.
   Check for plausible events and exit with Ctrl-C if it waits for more.
3. Run `BASIC BASIC\DEMOS\CONTROLS.BAS`. Move slowly in one direction, press Space,
   keep moving for 10–15 seconds, then move in the other direction and report again.
   Hold a mouse button while pressing Space; scroll the wheel and report again.
   POLLS should increase and
   movement totals should change. INPUT LOSS SAMPLES should stay zero. R resets
   totals; Q exits. The user confirms these checks passed on both CPU packages.
4. On each CPU, deploy the complete matching BASIC package and run:

   ```basic
   PRINT LEN(STR$(32767))
   PRINT VAL("  -32768tail")
   DIM A$(0):A$(0)="x"
   PRINT LEN(A$(LEN(STR$(0))))
   PRINT A$(0)
   BYE
   ```

   Expect `5`, `-32768`, a Range/depth error for the nested expression, then
   `x` and a normal shell return. No ROM or ATtiny update is needed for this pass.

5. Check a nontrivial SAVE/reload, not just a tiny program. Start BASIC with no
   file argument and enter each command separately:

   ```basic
   LOAD "BASIC\LEARN\ARRAYS.BAS"
   RUN
   SAVE "ARRCHECK.BAS"
   NEW
   LOAD "ARRCHECK.BAS"
   RUN
   INPUT A$
   ```

   Expect the same array results before and after reload. At INPUT, type a few
   characters and press Ctrl-C; expect Break and Ready. Run `INPUT A$` again,
   type `x` and Enter, then `PRINT A$`; expect `x` without stale characters.
   `BYE` returns to the shell. Use a different SAVE name if ARRCHECK.BAS is a
   file you want to keep.
The user confirms all five supplied checks passed on both systems (2026-11-30).
This closes the focused input/performance hardware milestone. Separate final
graphics/text/sprite candidate checks and the paused 6502 audible checks remain
in the BASIC release checklist.
