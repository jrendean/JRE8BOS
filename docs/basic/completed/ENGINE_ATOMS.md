# BASIC engine atom fast path

2026-12-06, baseline `db288d0`. Implemented and automatically validated on both
CPUs. ATOMCHK.BAS passed on both physical systems by user report, 2026-12-06.
No language, ABI, private format, bank capacity or input checkpoint change.

## Change and tradeoff

The engine was probing STICK, STRIG and MOUSE on every numeric atom, including
literals and single-letter variables. Skip those probes when a second letter is
absent. Guard NUL before looking ahead, and retain the shared keyword matcher
for case and full token boundaries. Both callers still use the same portable C;
native apps and shared OS services do not inherit BASIC parser policy.

| Warm workload | 6502 cycles before -> after | Z80 cycles before -> after |
| --- | --- | --- |
| Scalar loop | 8866000 -> 8719000 (1.66% faster) | 7705000 -> 7545000 (2.08% faster) |
| Numeric array | 10167000 -> 10122000 | 8245000 -> 8249000 |
| String mutation | 20562000 -> 20627000 | 16639000 -> 16639000 |
| LEN preparation | 15356000 -> 15362000 | 12624000 -> 12667000 |

These are end-to-end emulator measurements at simulated 10 MHz, including
module transfers, input checks and output. All warm runs retain zero SD reads.
Other cases trade small gains for regressions up to 0.34%; this is a modest
scalar improvement, not a general BASIC speedup or a physical timing result.
The [full cold/warm comparison](ENGINE_ATOMS_PROFILE.csv) retains all 18 rows.

Engine payload and total package grow **28 bytes on 6502, 14 on Z80**. Engine
headroom changes from 116 to 88 bytes and 2263 to 2249 respectively. BSS,
frontend length and reserved stack do not grow. BASIC.COM embeds the new exact
engine metadata, so replace it together with BASIC.OVL. Other seven package
files are byte-identical. [Before/after hashes](ENGINE_ATOMS_MANIFEST.csv) cover
all nine files per CPU. This change spends a small explicit code budget; it is
not memory recovery. Future engine features still need measured space work.

A first experiment put a first-letter dispatcher inside `basic_input_kind`.
It added 37/42 bytes and produced smaller scalar gains plus other regressions;
it was rejected. Only the atom guard above is retained. The experiment remains
in ignored local `output/experiments/basic-interpreter/rejected-dispatch.csv`.

## Findings guiding later work

Cached overlay bank service still accounts for roughly 73-89% of these 6502
warm workloads and 35-46% on Z80. Expression evaluation is about 0.5-6.4%.
The current Z80 is faster in these warm cases but slower on the cold scalar
run, so a general CPU-speed explanation would miss startup/loading costs.
These observations apply to this compiler/package/workload, not every program.

Next high-value experiments should reduce required module bytes/transitions or
cold load work, preserving parser order, mutable overlay state, cache
invalidation and input cadence. Do not add a same-module flag without evidence:
previous transition profiles already found no redundant same-role reloads.
Partial suffix restoration needs a proven code/DATA/BSS lifetime contract before
implementation; it cannot assume retained overlay bytes are immutable.

## Automatic validation and cost

- One paired cold/warm profile per CPU for the baseline and each of two candidates;
  existing five workloads, with result checks and cycle conservation. No device,
  long-song, full release or unrelated hardware suites were repeated.
- `tests/basic/input_kind.c` tests the reduced engine evaluator used in guest
  builds (the ordinary monolithic language fixture has different feature flags).
  Both compiler targets pass all byte-prefix, case/token, signed/scalar/device
  expression and invalid-index checks. Numeric results after an error are not a
  contract and are deliberately not asserted.
- `ATOMCHK.BAS` passes through the existing native guest on both CPUs. It checks
  S/M scalar names, literals, arithmetic, arrays and all three device functions;
  no mouse movement, controller or other interaction is required.
- Existing instruction-boundary stack sampling passes that guest case: 6502
  uses 216 software-stack bytes (296 reserved bytes remain); Z80's observed
  minimum SP is $8185 (389 bytes above its boundary). These are sampled cases,
  not a worst-case stack proof. Both normal production memory gates pass.

Local logs: `output/logs/basic-interpreter-{baseline,atom-profile,atom-check,
dispatch-test,memory}.log`. Profile detail is under
`output/tests/basic/performance/interpreter-{baseline,atom}*.csv`; private
before/after packages are under `output/experiments/basic-interpreter`.

Reproduce with the existing `scripts/build/build_basic.ps1` on each CPU, then
`scripts/performance/profile_basic.ps1 -Warm -Executable output/tests/basic-interpreter-guest.exe`
(or rebuild that host harness through `Build-HostGuestHarness`). The focused
compiler fixture is registered in `scripts/test/test_basic.ps1`; while iterating, run
`test_portable_fixture.ps1 -Name basic-input-kind` with its recorded source/define
arguments there instead of repeating the full suite. Native acceptance uses
`tests/basic/smoke.ps1 -Case atom-check`. No new emulator or assembly is involved.

[Recorded automatic and hardware results](ENGINE_ATOMS_RESULTS.csv) retain the acceptance scope.

## Accepted hardware check (historical)

The following scoped procedure passed on both boards; it is retained as evidence, not a recurring test request. Refresh the matching BASIC SD package and example from `output/sd/<cpu>` when reproducing it.
ROM and ATtiny images are unchanged. On each board run only:

```text
BASIC BASIC/TESTS/ATOMCHK.BAS
```

Expect `PASS: ENGINE ATOMS, ARRAYS AND DEVICE FUNCTIONS`, no FAIL/error, then the
shell prompt. It needs no interaction. This is the entire hardware request for
this change; prior audio, controls, graphics and release checklists stay closed.
Acceptance is complete. This report and its CSV evidence are archived together.
