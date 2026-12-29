# Shared lexer code-space recovery

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

Measured 2026-12-01 against hardware-accepted commit `7592b28`. This bounded
shared C change shrinks five BASIC overlays on each CPU, without changing
language behavior, ABI, private format, data layout or memory reservations.

ASCII uppercasing and letter tests use byte-sized range checks; the letter
test folds the case bit directly instead of calling the uppercase helper.
Whitespace scanning advances a local pointer and publishes the final cursor.
No assembly implementation, new module or persistent workspace is added.

## Space recovered

| Overlay | 6502 payload before → after | Z80 payload before → after |
|---|---:|---:|
| BASIC | 14986 → 14966 | 13130 → 13108 |
| BASICDEV | 14460 → 14440 | 12684 → 12662 |
| BASICIO | 15091 → 15071 | 13757 → 13735 |
| BASICSTR | 15104 → 15084 | 13307 → 13285 |
| BASICMEM | 14741 → 14721 | 12276 → 12254 |

Stored payload totals fall 100/110 bytes on 6502/Z80. Each affected region gains
20/22 bytes; overlay reservations stay fixed. The 6502 engine has 138 bytes free
and its previously full string module has 20. Z80 engine reserve becomes 1994
bytes. BSS and frontend sizes remain unchanged, including frontend free space
of 28/322 bytes. Source/string limits, peak bank/catalog use, writer workspace
and stack boundaries are unchanged. Kernels, BASICCTL and FWRITE are unchanged;
frontend metadata matches the five new overlay tuples.

This is a small first recovery. Larger moves still require further space work.
Keyword-table and initialization/branch rewrites were measured and left out
because their code-size or runtime tradeoffs were worse.

## Runtime measurements

Existing emulator at 10 MHz, IRQ disconnected; all warm cases retain zero SD
reads. The [22-workload CSV](CODE_SPACE_PROFILE.csv) compares with
[ARRAY_WRITE_PROFILE.csv](ARRAY_WRITE_PROFILE.csv).

6502 warm scalar execution rises 1.6% (9.020 → 9.166 million cycles), warm arrays
0.5% (10.031 → 10.080 million), and graphics 0.1%; string, LEN and three-PRINT
cases are unchanged at reporting granularity. Sampled Z80 warm cases improve
0.08–1.2%, including scalar 9.055 → 8.945 million cycles. These are code-space
tradeoffs and emulator timings, not a general speedup or hardware timing claim.
Z80 cold scalar SD reads fall 112→110 and arrays 108→106. Other measured
SD-read counts are unchanged.

Reproduce after a complete matching build and host-harness build:

```powershell
.\scripts\performance\profile_basic.ps1 -Warm -IncludeDevice -Label code-space
```

Local profiling logs use `code-space-selected`. The implementation keeps the
accepted array-write path and its eight-restore warm array workload.

## Validation

The compiler media fixture now tests all 256 byte values for uppercase
conversion, letter classification, case-insensitive token boundaries and
whitespace stopping/cursor position. This includes punctuation, NUL and high-bit
bytes and executes with both production compilers. The existing language,
array-write, media and overlay checks remain in place.

All 128 frozen guest cases pass (64 per CPU), including 3,000-report input at
80 Hz, recovery, stack stress, source/context work, SAVE/reload and all 70 module
failures. Sampled minimum stack margins remain 145 bytes on 6502 and 66 on Z80.
All 13 simulator and 13 native language suites, both compiler media/overlay
fixtures, both memory gates and all 22 profile result/cycle/payload checks pass.
Stack sampling does not prove the worst possible depth.

The [manifest](CODE_SPACE_MANIFEST.csv) and [results](CODE_SPACE_RESULTS.csv)
identify the candidate. Frozen local evidence is under
`output/tests/basic/release`:

- 6502: `b08d76d828a24ea98db2670d45fd9f19`.
- Z80: `48eb45b7fd6843f9903fa0f4660f048c`.

Both SD trees and managed emulator images are refreshed. All 18 staged hashes
match the frozen candidates. BASIC.COM and the five affected overlays change
on each CPU; retain the complete matching package when deploying.

## Hardware checks

Change-specific scope: leading whitespace, mixed-case keywords/variable names and preserved string case. The three focused parser commands in [the later parser report](CALL_CONVENTION.md#hardware-checks) illustrate the minimum for equivalent helper changes. The array/storage/controls procedures below record the broader checks actually performed, not requirements to repeat.

Passed on both systems by user report (2026-12-01). This completes acceptance
of the bounded lexer recovery; the steps below are retained for reproduction.
Copy all eight
matching BASIC files from `output/sd/<cpu>/OS` into `OS` on both boards.
Only SD app files need updating.

1. In interactive BASIC enter `   pRiNt ( 2 + 3 ) * 4`; expect 20.
   Enter `a=7:pRiNt a`; expect 7.
2. Run `BASIC BASIC\LEARN\ARRAYS.BAS` and `BASIC BASIC\LEARN\STRINGS.BAS`; expect normal
   example output. Repeat the array SAVE/NEW/LOAD/RUN sequence from
   [the accepted array-write checks](ARRAY_WRITE.md#hardware-checks).
3. Run `BASIC BASIC\DEMOS\CONTROLS.BAS`. Move/scroll/hold buttons, use Space for
   reports, R to reset and Q to exit; expect changing totals and zero loss.
   Verify the interactive `10 GOTO 10` / RUN / Ctrl-C check still returns a
   usable prompt. Use NEW before entering that loop.

Audio/PSG work remains paused.
