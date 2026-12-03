# BASIC session/parser and loader code-space recovery

Completed automated validation on 2026-12-02 against `bdb6ee3`. This is a
behavior-preserving cleanup following accepted read channels, with no new
hardware scenario. Language, source/string capacities, bank/catalog limits,
stack reservations, OS ABI and private format 15 remain unchanged.

## Retained changes

- RUN/LIST/NEW share a trailing-text validator, retaining standalone syntax and
  checked token boundaries. The helper uses existing per-compiler call macros.
- Banked integer values and prepared numeric literals sign-extend their high
  byte explicitly. The same C code works with both 16-bit targets and wider
  native-host ints. Each affected 6502 overlay saves 32 bytes; Z80 spends three.
- The shared overlay loader closes failed reads/headers through one cleanup
  path, preserving identity, bounds, CRC, exact-layout and EOF validation.
  BASIC frontends save 85 bytes on 6502 and 11 on Z80. VI can use the same
  source improvement when rebuilt; its deployed package is unchanged here.

## Measured space

| Region | 6502 before -> after free | Z80 before -> after free |
|---|---:|---:|
| Fixed frontend/context | 2 -> 87 bytes | 246 -> 257 bytes |
| Engine | 1 -> 56 bytes | 2,287 -> 2,303 bytes |
| String overlay | 6 -> 38 bytes | 1,809 -> 1,806 bytes |

Whole nine-file BASIC packages shrink by 300 bytes on 6502 and 12 on Z80.
These are bounded gains; further features still require careful placement.
Checked-addition and alternative dispatch experiments did not offer a useful
space tradeoff and were discarded. No new assembly or module transition was added.

Paired emulator profiles contain 18 samples per revision at simulated 10 MHz:
[before](SESSION_SPACE_BEFORE.csv), [after](SESSION_SPACE_AFTER.csv). Warm
workloads retain zero SD reads. Changes range from 0.69% fewer cycles to 0.22%
more; this is code-space recovery, not a general performance-speedup claim.

## Validation and delivery

Fourteen sim65 language fixtures pass; the changed core and array fixtures
were rerun on final code with sim65 and native MSVC. Numeric decoder checks
cover all 256 high bytes against five low-byte boundaries (1,280 patterns),
including negative extremes. Direct command tests reject trailing arguments
and colon continuations. Both production compilers' overlay-reader fixtures
pass boundary, identity/read-fault and close-on-error checks.

All 12 final guest checks pass (five on 6502, seven on Z80). They cover ordinary parsing/edit/load/save, numeric arrays,
numeric/string functions, repeated file-channel launches and loader faults.
See [results](SESSION_SPACE_RESULTS.csv) and [package hashes](SESSION_SPACE_MANIFEST.csv).
Both memory gates pass; SD folders and managed images contain matching files.
Logs and baseline/candidate snapshots remain under `output/space-*.log` and
`output/tests/basic/space-recovery/`.

No earlier hardware suite needs repeating for this cleanup. Continue with small
math/random additions, graphical scrolling and sprite/image resources as ordered
in [the active backlog](../BASIC_NEXT_WORK.md). Write channels, multidimensional
arrays and larger language designs are deferred unless the demo requires them.
