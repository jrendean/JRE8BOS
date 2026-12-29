# Numeric array writes in the BASIC engine

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

Measured against hardware-accepted commit `5f82e1c`, using the
[transition profile](MODULE_TRANSITIONS.md), 2026-12-01. The same shared C
implementation serves both CPUs. Numeric array assignments now finish inside
the loaded engine, avoiding a BASICMEM round trip for each assignment.

## Implementation and limits

The interpreter still yields a NUMASSIGN request. The guest adapter handles it
after dispatch/run-loop calls unwind, using the existing `basic_numeric_assign`
and `basic_value_set` helpers, then resumes in the same engine image. Unwinding
keeps recursive target parsing out of the engine's deepest dispatch stack.
Errors still pass through normal resume/cleanup and reporting.

DIM, string commits and other memory-module requests retain their existing
paths. Scalar assignment retains its existing fast path. The non-overlay
interpreter still uses its existing request handling. No second parser, assembly
implementation, public ABI change or private-format change is introduced.

| Engine region | Before payload/BSS | After payload/BSS | End | Free below $7D00 |
|---|---:|---:|---:|---:|
| 6502 | 14533/0 | 14986/0 | $7C8A | 118 |
| Z80 | 12667/2 | 13130/2 | $754C | 1972 |

Engine code grows 453/463 bytes on 6502/Z80. Frontend sizes stay 4326/510 and
3646/896, with 28/322 bytes free. The frontend metadata changes to match the new
engine. Source, strings, banks/catalog slots, scratch and stack reservations are
unchanged. Kernels and the other six overlay files remain byte-identical.

## Measurements

Existing emulator, 10 MHz, IRQ disconnected. Warm RUNs repeat without edits;
all warm cases retain zero SD reads. These are cycle measurements, not hardware
timing claims. Cold means the first RUN after editing, with cold service caches;
the engine is already loaded. Initial BASIC startup is measured separately below.

| Array workload | Before, million cycles | After, million cycles | Reduction |
|---|---:|---:|---:|
| 6502 cold | 50.233 | 40.516 | 19.3% |
| 6502 warm | 19.727 | 10.031 | 49.2% |
| Z80 cold | 52.701 | 44.715 | 15.2% |
| Z80 warm | 16.997 | 8.995 | 47.1% |

Four assignment round trips disappear. The warm array case restores modules
eight times rather than sixteen; its only memory-module round trip is DIM.
Both CPUs record four `basic_numeric_assign` entries in BASIC rather than
BASICMEM. The remaining larger engine copies cause a tradeoff: other measured
workloads take 0.2–2.6% more cycles. Warm three-PRINT rises 2.6% on 6502 and
1.8% on Z80; warm scalar execution rises 1.2%/1.3%. Code-space recovery and
further transfer reductions remain ongoing work.

Initial BASIC startup also grows: 25.007→25.507 million cycles on 6502 and
28.502→29.152 million on Z80, about 2.0%/2.3%. SD reads rise 109→111 and 91→93.
SD-read counts within the 22 measured RUN/PRINT workloads are unchanged.

The [cycle CSV](ARRAY_WRITE_PROFILE.csv) retains all 22 workloads, and the
[transition CSV](ARRAY_WRITE_TRANSITIONS.csv) records the changed copy paths.
The baseline is [MODULE_TRANSITIONS_PROFILE.csv](MODULE_TRANSITIONS_PROFILE.csv).
Local logs use `array-write-checked` under `output/tests/basic/performance`.

```powershell
.\scripts\performance\profile_basic.ps1 -Warm -IncludeDevice -Label array-write
```

## Focused validation

The new `array-write` guest case checks valid and over-depth nested targets,
missing arrays, malformed assignment, trailing syntax and IF/ELSE skipping,
division/range errors preserving the old
element, and LEN preparation in both target and value. It also loops on array
writes while 300 mouse reports arrive at 80 Hz, cancels with Ctrl-C, then checks
POLL returns exactly 300/300 movement with zero loss. Both CPUs pass.

In that focused case the 6502 has 308 bytes of sampled C-stack margin and uses
89 bytes of hardware stack; Z80 retains 71 bytes of system-stack margin. These
are samples, not a proof of worst-case stack use. Both memory gates pass.
The same focused case passes on the accepted baseline, whose Z80 margin is
50 bytes, providing a direct behavior and stack comparison.

## Automated acceptance and staging

All 128 frozen guest cases pass (64 per CPU), including all 70 module-failure
cases, maximum-source/context tests, SAVE/reload, stack stress, the new focused
case and 3,000-report sustained input at 80 Hz. Overall sampled minimum margins
remain 145 bytes of 6502 C stack and 66 bytes of Z80 system stack. The new
focused case reaches 89 bytes of 6502 hardware-stack use.

All 13 simulator and 13 native language suites pass, along with both compiler
media and aligned-overlay fixtures. Both memory gates pass. The profiler passes
22 result/cycle/payload checks. These are focused regression results, not closure
of the broader BASIC release or paused audio work.

The [package manifest](ARRAY_WRITE_MANIFEST.csv) and
[per-case results](ARRAY_WRITE_RESULTS.csv) identify the candidate. Frozen local
evidence is under `output/tests/basic/release`:

- 6502: `66c63490416a44ef9520f94457c73935`.
- Z80: `d7897500b6004b83bd838286b034265d`.

Both SD trees and managed emulator images are refreshed. All 18 staged package
files match the frozen manifests. Only BASIC.COM and BASIC.OVL change on each
CPU; retain the complete matching package when deploying.

## Hardware checks

Change-specific scope: numeric array assignment, preservation after a failed assignment, and cancellation of an array-write loop. SAVE/LOAD and general controls checks below were broader historical regressions; they are not minimum requirements for another array-write-only patch.

Passed on both 6502 and Z80 by user report (2026-12-01). This completes
acceptance of the array-write optimization; the steps below are retained for
reproduction. Update the matching
eight BASIC files in `OS` from `output/sd/<cpu>/OS` on each board: BASIC.COM,
BASIC.OVL, BASICCTL.OVL, BASICDEV.OVL, BASICIO.OVL, BASICSTR.OVL, BASICMEM.OVL
and FWRITE.OVL. The frontend and engine must match. No kernel, ROM or ATtiny
update is needed.

1. Run `BASIC BASIC\LEARN\ARRAYS.BAS`; expect `ARRAY SUM=21`, `ENDS=1,6` and
   `SCALAR A=99`. In interactive BASIC, LOAD the example, SAVE under a new name,
   NEW, LOAD the copy and RUN again.
2. At an interactive BASIC prompt enter NEW, then
   `DIM A(2):A(1)=5:A(1)=A(1)+1:PRINT A(1)`. Expect 6.
   Enter `A(1)=1/0`; expect Division by zero. `PRINT A(1)` should still give 6.
3. Enter NEW, `10 DIM A(0)`, and `20 A(0)=A(0)+1:A(0)=0:GOTO 20`.
   RUN, move the mouse briefly, then press Ctrl-C. Expect Break and a usable
   prompt; `PRINT 1` should work. BYE leaves BASIC.
4. Run `BASIC BASIC\DEMOS\CONTROLS.BAS`. Move, scroll and hold/release buttons;
   Space reports should change with zero input loss. R resets and Q exits.

Repeat on both CPUs. Audio/PSG testing remains paused.
