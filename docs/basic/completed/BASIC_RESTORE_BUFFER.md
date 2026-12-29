# Z80 BASIC restore buffer

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

The warm profile identified repeated cached module copies as the largest
language-workload cost. A dedicated 256-byte flat buffer now replaces the
96-byte interpreter scratch buffer for Z80 module restores only.
Input is serviced after every chunk. Snapshot writes and ordinary source/value
transfers retain their existing 96-byte workspace and checkpoints.

The buffer belongs to the fixed frontend, below the mapped bank window.
It does not enlarge the shared interpreter structure or change private format
14, the public ABI, bank reservations, source/string limits or stack boundaries.
It adds 256 bytes of BSS and three bytes of code. Z80 BASIC.COM is 3646 bytes,
BSS is 896 bytes and the frontend ends at `$3EBE`, leaving 322 bytes free.
The 6502 frontend rebuild is byte-identical to the accepted version.

A 256-byte buffer was chosen to reduce call overhead while retaining frontend
headroom. It is not a claim that this size is optimal. A larger size would also
increase the interval between input checks and consume more fixed RAM.

## Measurements

Both packages use the same overlays and kernel from accepted commit `291f4d2`.
Measured with the existing emulator at 10 MHz, IRQ disconnected, 2026-12-01.
Warm RUNs repeat without edits and assert zero SD reads. Lower cycles are better.

| Z80 workload | Before, million cycles | After, million cycles | Reduction |
|---|---:|---:|---:|
| Scalar, cold / warm | 48.605 / 13.351 | 46.000 / 8.946 | 5.4% / 33.0% |
| Array, cold / warm | 63.556 / 29.546 | 52.701 / 16.997 | 17.1% / 42.5% |
| String, cold / warm | 52.149 / 34.304 | 38.641 / 19.825 | 25.9% / 42.2% |
| LEN, cold / warm | 40.704 / 22.775 | 32.097 / 13.275 | 21.1% / 41.7% |
| Three PRINT statements | 7.725 | 5.067 | 34.4% |
| Graphics, cold / warm | 97.394 / 63.045 | 89.795 / 53.694 | 7.8% / 14.8% |

Warm scalar cached bank-service calls fall from 700 to 264; arrays fall from
2000 to 754. Mapped payload bytes are unchanged for corresponding warm cases:
the gain comes from fewer service calls, loop iterations and empty input
checks, rather than reduced program capacity. Cold SD reads are unchanged.
These cycle reductions are emulator results; hardware timing remains separate.

The [before CSV](BASIC_WARM_PROFILE.csv) and
[candidate CSV](BASIC_RESTORE_BUFFER_PROFILE.csv) retain every measured bucket.
Reproduce after building the matching frontend and guest harness:

```powershell
.\scripts\performance\profile_basic.ps1 -Machine z80 -Warm -IncludeDevice -Label restore-buffer
```

## Automated acceptance

All 63 frozen Z80 release cases pass, including 3,000 continuous reports at
80 Hz, overflow/loss recovery, Ctrl-C, SAVE/reload, maximum-source/context work,
graphics, stack stress and all 35 module-failure cases. The smallest sampled
Z80 stack margin remains 66 bytes, matching the accepted package. Sampling is
not a worst-case stack proof.

The 6502 frontend rebuild is byte-identical; its smoke and warm-program cases
pass. Both platform memory gates pass. All 17 unchanged production files match
the accepted manifest; only Z80 BASIC.COM changes. Candidate identities and
individual results are recorded in the [manifest](BASIC_RESTORE_BUFFER_MANIFEST.csv)
and [results](BASIC_RESTORE_BUFFER_RESULTS.csv). Frozen local evidence is under
`output/tests/basic/release/efc00ab4a4264ed8b7c53221ba4795ea`.

## Hardware checks

Change-specific scope: the Z80 warm restore path and retained input while it runs. A warm program run and a focused controls check cover that interaction. The original SAVE/reload and general shell checks below are historical regressions, not recurring requirements; unchanged 6502 binaries need no retest.

Passed on Z80 by user report (2026-12-01). This completes acceptance of the
restore-buffer optimization; the steps below are retained for reproduction.

Copy the new `output/sd/z80/OS/BASIC.COM` to `OS` on the Z80 SD card. Existing matching overlays, SYSTEM,
ROM and ATtiny firmware are unchanged.
The staged SD tree and managed Z80 emulator image are refreshed.

1. Run `BASIC BASIC\DEMOS\CONTROLS.BAS`, move and scroll, hold/release buttons, and
   use Space for reports. Expect changing totals and zero input-loss samples.
   Use R to reset and Q to exit. Confirm `INPUT WATCH 20` still receives events;
   Ctrl-C exits the watch if it is still waiting for reports.
2. Run `BASIC BASIC\LEARN\ARRAYS.BAS`. In interactive BASIC, LOAD that example,
   SAVE it under a new filename, NEW, LOAD the saved copy and RUN it again.
   Expect the usual results and no errors.
3. At an interactive BASIC prompt enter `10 GOTO 10`, RUN, then Ctrl-C.
   Expect a Break report and a usable prompt; `PRINT 1` should work afterward.

Audio tests remain on hold. No new 6502 hardware test is required for a
byte-identical package.
