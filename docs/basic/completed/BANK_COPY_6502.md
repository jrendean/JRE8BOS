# 6502 resident bank-copy loop

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

Measured 2026-12-01 against hardware-accepted commit `47eccda`. This is a shared
OS bank-service optimization, measured with BASIC callers. Z80 code and all
BASIC packages remain unchanged; only 6502 SYSTEM.BIN changes.

The C read/write loops now advance the flat buffer pointer and remaining
length, using a byte-sized local chunk bounded by the existing 16-byte resident
buffer. Reads retain their clipped byte count before consuming the remaining
length. Range validation, zero-length behavior, physical bank splitting and
flat mapping on return are unchanged. Existing mapping helpers are unchanged;
no assembly implementation is added.

SYSTEM.BIN shrinks from 31,874 to 31,832 bytes, leaving 168 bytes before `$FE00`.
Resident BSS remains `$0200..$03E4`; HIGHBSS remains `$2600..$2BF7`, with eight
bytes free below `$2C00`. App limits, the 16-byte bounce buffer, bank allocations,
ABI, source/string capacities and stack reservations are unchanged.

## Measurements

Existing emulator at 10 MHz, IRQ disconnected. Warm RUNs repeat without edits
and assert zero SD reads. The kernel is selected from the same saved package
as BASIC; the profiler now passes BasicRoot as SystemRoot explicitly.

| 6502 workload | Before, million cycles | After, million cycles | Reduction |
|---|---:|---:|---:|
| Scalar, cold / warm | 40.767 / 9.880 | 39.831 / 8.917 | 2.3% / 9.7% |
| Array, cold / warm | 53.066 / 22.516 | 50.232 / 19.728 | 5.3% / 12.4% |
| String, cold / warm | 41.380 / 25.969 | 38.169 / 22.763 | 7.8% / 12.3% |
| LEN, cold / warm | 32.442 / 17.079 | 30.434 / 14.942 | 6.2% / 12.5% |
| Three PRINT statements | 5.763 | 5.145 | 10.7% |
| Graphics, cold / warm | 67.770 / 37.616 | 65.617 / 35.470 | 3.2% / 5.7% |

All eleven cases preserve SD reads, mapped read/write byte counts and bank-call
counts, and pass exact cycle conservation. These are emulator measurements;
hardware speedups have not been timed. The [baseline](BASIC_WARM_PROFILE.csv)
and [candidate counters](BANK_COPY_6502_PROFILE.csv) retain full attribution.

```powershell
.\scripts\performance\profile_basic.ps1 -Machine 6502 -Warm -IncludeDevice -Label bank-copy
```

The shared bank probe additionally checks lengths 0, 1, 15, 16, 17, 31, 32, 33,
255, 256, 257, 511, 512 and 513 across a physical bank boundary, compares every
returned byte and checks the destination tail guard. Existing bad-range,
invalid-object, clipped-read and zero-length checks remain. Both CPU probes
pass, and both platform memory gates pass.

## Automated acceptance

All 63 frozen 6502 release cases pass, including sustained 3,000-report input at
80 Hz, overflow/recovery, Ctrl-C, SAVE/reload, maximum source, context restoration,
graphics and all 35 module-failure cases. The sampled C-stack margin remains
145 bytes. Adapter clock phases remain at least 1,343 cycles, above the required
1,200 at 10 MHz. Final source rebuilds produce the same frozen kernel bytes.

The Z80 kernel rebuild is byte-identical and its smoke/bank-probe checks pass.
All 17 unchanged app/kernel files match the accepted packages. The separate
final bank-probe check uses different patterns in each 256-byte page to catch
pointer wrapping. No firmware or emulator model changes are involved.

The [manifest](BANK_COPY_6502_MANIFEST.csv) and
[per-case results](BANK_COPY_6502_RESULTS.csv) identify the frozen package.
Local evidence is under
`output/tests/basic/release/7d0e967be2f7406f8d1fb0bae1d3c796`.
Stack sampling is not a proof of the worst possible stack depth.

## Hardware checks

Change-specific scope: 6502 resident bank transfers, exercised by an array program and a repeated warm RUN. Add input/storage checks only when their interaction with the changed transfer path needs physical confirmation. The broader original steps below are historical; unchanged Z80 binaries need no retest.

Passed on 6502 by user report (2026-12-01). This completes acceptance of the
resident bank-copy optimization; the steps below are retained for reproduction.

Copy `output/sd/6502/SYSTEM.BIN` to the
6502 SD root. Existing BASIC/overlay files, ROM and ATtiny firmware are unchanged.
Reboot the 6502 so the new resident kernel is loaded.
The staged SD tree and managed 6502 emulator image are refreshed and match the
frozen candidate.

1. Run `BASIC BASIC\DEMOS\CONTROLS.BAS`. Move, scroll and hold/release buttons; Space
   reports should change with zero input loss. Use R to reset and Q to leave.
   Run `INPUT WATCH 20` afterward; Ctrl-C exits if it is waiting for more input.
2. In interactive BASIC, LOAD `BASIC\LEARN\ARRAYS.BAS`, RUN, SAVE under a new filename,
   NEW, LOAD the saved copy and RUN again. Expect the usual output and no errors.
3. Enter NEW, `10 GOTO 10`, then RUN. Press Ctrl-C; expect Break and a usable
   prompt. `PRINT 1` should work afterward; BYE returns to the shell.

Audio/PSG tests remain on hold. No Z80 hardware
retest is needed for its unchanged package.
