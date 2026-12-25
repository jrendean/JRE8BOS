# Shared module-transition profile

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

Measured 2026-12-01 against hardware-accepted commit `5f82e1c`, including the
accepted Z80 restore buffer and 6502 resident bank-copy loop. This change adds
host-only counters. All 18 production package files retain their accepted hashes;
no SD update or hardware test is required.

## Findings

All warm cases have zero SD reads. The following counts cover completed cached
module restores during each measured command, including entry from and return
to the control module. Ordinary source/variable accesses are excluded from the
copied-byte columns.

| Warm workload | Restores | 6502 bytes copied | Z80 bytes copied | 6502 transfer share | Z80 transfer share |
|---|---:|---:|---:|---:|---:|
| Scalar loop | 6 | 76,721 | 67,060 | 72.6% | 61.5% |
| Numeric array | 16 | 223,091 | 191,775 | 95.4% | 92.4% |
| String mutation | 18 | 254,233 | 220,060 | 94.2% | 90.9% |
| LEN preparation | 12 | 165,632 | 144,982 | 93.5% | 89.5% |
| Three PRINT statements | 4 | 47,097 | 40,636 | 77.2% | 65.8% |
| Graphics loop | 12 | 163,056 | 142,490 | 38.8% | 21.8% |

The matrix contains no same-module reloads in these 22 measured commands.
A generic "already loaded" flag therefore has no demonstrated benefit here.
The costly pattern is returning through the engine between operations:

- Numeric arrays: five BASIC→BASICMEM→BASIC trips, including four observed
  calls to `basic_numeric_assign` and one DIM operation.
- LEN: three BASIC→BASICSTR→BASIC preparation trips, followed by a PRINT trip.
  Both CPUs record three `basic_prepare`/`basic_string_number` calls.
- Strings: four assignments follow BASIC→BASICSTR→BASICMEM→BASIC, with parsing
  and evaluation in BASICSTR and commit in BASICMEM. The sample also prints once.
- FOR setup causes one BASIC→BASICIO→BASIC trip in these loop examples.
  The three adjacent PRINTs already share one BASICSTR visit; the graphics
  sample already batches adjacent device statements. Retain those optimizations.

The matrix is aggregated by source, destination and transfer mode, not an
ordered event log. Operation descriptions above combine entry counters with
the existing dispatch and request paths in the shared C implementation.

## First implementation experiment

The numeric-array experiment is now implemented; see
[candidate results and hardware checks](ARRAY_WRITE.md). The counts and free-space
figures below describe the accepted profiling baseline, before that change.

Keep numeric array assignments in the engine by reusing the existing shared
`basic_numeric_assign` and `basic_value_set` helpers. The engine already includes
the target parser for array reads and binds a working bank-write adapter.
This avoids adding another parser or a CPU-specific language implementation.
Keep DIM, string commits and fallback requests in their existing modules.

Four assignment round trips currently account for approximately 9.87 million
6502 cycles and 8.17 million Z80 cycles: about 50% and 48% of the warm array
case. This estimate uses four-fifths of the five measured memory round trips.
It describes the current copy budget, not a promised speedup. Added engine bytes,
remaining copies and changed call depth must be measured in the candidate.

The 6502 engine has 571 bytes free; its fixed frontend has only 28. Reuse the
helpers within those gates, or recover space before moving functionality.
Target parsing/evaluation would execute deeper in the engine's call chain, so
stack checks are essential despite removing transfers. Preserve array errors,
evaluation order, prepared expressions, source positions, input retention and
Ctrl-C. Compare scalar/string/device workloads as well as arrays, and require
both-CPU compiler, language, stack and sustained-input acceptance.

String parse/commit co-location and numeric-function preparation are later
candidates. The 6502 string module already reaches its region limit, so those
changes require code-space recovery or a measured repartition first.

## Reproduction and evidence

Build the host harness through the [test guide](../../../tests/basic/README.md), then:

```powershell
.\scripts\performance\profile_basic.ps1 -Warm -IncludeDevice -Label module-transitions
```

Alongside the existing cycle CSV, the script exports `-transitions.csv` and
`-entries.csv`. Host scopes identify loads/restores at fixed entry points and
recognize the resulting module by its immutable payload prefix. Counts include
self-reloads if present. Entry counters identify selected expression/preparation
functions. No guest code or emulator device model is instrumented.

Transfer cycles include nested bank service and input capture. They overlap
the exclusive ATTRIBUTION buckets and must not be added to them. Cached restore
scopes exclude the caller's subsequent BSS clearing and dispatch. SD load scopes
include checked loading/CRC. Initial cache snapshot writes are outside the
transition matrix and remain in the existing cycle buckets. These no-injected-input workloads verify that every
cached edge reads exactly payload-size × calls and writes no mapped bytes.

All 22 workload results, exact cycle conservation and payload checks pass.
Their simulated cycles and SD reads match runs with profiling disabled. Both
CPU production packages match the existing accepted manifests. The host harness
builds with MSVC `/W4 /WX`; the original five-workload profiler mode also passes.
Full guest release sweeps are not repeated for unchanged guest binaries.

- [Cycle profile](MODULE_TRANSITIONS_PROFILE.csv).
- [148 source/destination/mode rows](MODULE_TRANSITIONS.csv).
- [116 function-entry rows](MODULE_TRANSITION_ENTRIES.csv).

Local logs use the label `module-transitions` under
`output/tests/basic/performance`. These are emulator measurements, not new
hardware timing evidence. Audio/PSG work remains paused.
