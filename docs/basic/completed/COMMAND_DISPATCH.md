# BASIC command dispatch: code-space recovery

Implemented and hardware-accepted on both systems by user report (2026-12-02). Baseline: `eed8c05`.
This replaces the engine's long statement-keyword chain with a compact lookup
table and local-action switch. It adds no language syntax.

Statement names and actions come from one definition list. Matching reuses the
existing case-insensitive lexer and its identifier-boundary checks. Single-letter
references bypass keyword lookup. Existing request IDs, local actions, END/STOP
aliases, LET/MID$ behavior and device-command fallback are retained. The FILES
literal-path path and direct LOAD/SAVE/RUN/LIST/NEW commands keep their existing
handling. No evaluator frame or lookup state survives an overlay yield.

## Space and performance

| CPU | Engine payload before | After | Recovered | Remaining code/BSS space |
|---|---:|---:|---:|---:|
| 6502 | 15,093 | 14,706 | 387 bytes | 11 -> 398 bytes |
| Z80 | 13,097 | 12,539 | 558 bytes | 2,005 -> 2,563 bytes |

6502 code ends at $7B72; Z80 code/BSS ends at $72FD. Only BASIC.COM and
BASIC.OVL change among the eight package files. The other six remain byte-identical
to the accepted baseline. Package totals shrink to 99,472/85,193 bytes (6502/Z80).
Fixed context, source/string limits, bank/catalog allocation, stack reservations,
OS ABI and private package format 14 are unchanged. Both memory gates pass.

Warm RUN cycle reductions at simulated 10 MHz:

| Workload | 6502 | Z80 |
|---|---:|---:|
| Scalar loop | 6.28% | 8.17% |
| Numeric arrays | 2.39% | 3.41% |
| String loop | 1.42% | 2.28% |
| Numeric functions | 1.44% | 2.93% |

Measurements include interpreter and module-transfer overhead, rather than an
isolated lookup loop. All measured cold samples and PRINT also use fewer cycles; every warm sample
retains zero SD reads. These are bounded emulator workloads, not physical
timings or a universal speedup claim. The paired profiles contain 36 total
samples with module/copy attribution:
[baseline](COMMAND_DISPATCH_BEFORE.csv), [candidate](COMMAND_DISPATCH_AFTER.csv).
Matching entry/transition CSVs retain the detailed attribution beside this report.

## Validation scope

Fourteen language fixtures and the FILES fixture pass with sim65 and native
MSVC. Both production compilers' device and overlay-read fixtures pass. New
checks exercise keyword prefixes/digit suffixes, tabs and mixed case, all 26
single-letter variables and a stored program spanning the table's control-flow
and data requests. Fixture failures now print the active BASIC line.

All 56 focused guest cases pass (28 per CPU). The sweep covers dispatch,
normal language/load/save, flow, I/O,
arrays, string commits/input/functions/depth, conditionals, FILES/DATA, device
services/input retention, graphical text/PRINT, sprites, memory and stack stress.
Sampled minimum stack margins are 130 bytes on 6502 and 62 on Z80, matching the
preceding candidate. These are sampled paths, not a worst-case stack proof.
See [results](COMMAND_DISPATCH_RESULTS.csv) and
[matching package/script hashes](COMMAND_DISPATCH_MANIFEST.csv). Managed SD
folders and emulator images are refreshed. Local logs/snapshots are under
`output/dispatch-*.log` and `output/tests/basic/dispatch/`.

## Accepted hardware scenario per CPU

Both physical systems passed CMDCHK.BAS by user report (2026-12-02).
The procedure below records that acceptance; it is not a recurring test request.

From the matching `output/sd/<cpu>` folder, update:

- `OS/BASIC.COM`
- `OS/BASIC.OVL`
- `BASIC/TESTS/CMDCHK.BAS`

The other BASIC package files are unchanged from the accepted deployment. Run:

```text
BASIC BASIC/TESTS/CMDCHK.BAS
```

No interaction is needed. Expect two PASS lines, then
`COMMAND CHECK COMPLETE` and the shell prompt, with no FAIL or BASIC error.
This covers assignments, loops, mixed READ, IF/ELSE, GOTO, GOSUB/RETURN,
RESTORE and STOP. No previous hardware scenario needs repeating for this change.

This recovers engine space for future functionality. Other overlays retain
their existing limits; sequential file-channel work still needs a bounded
design and adequate space in its owning service module.
