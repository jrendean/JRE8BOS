# Sector-aligned BASIC overlay reads

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

Follow-up to hardware-accepted commit `04aad86`, 2026-11-30. Automated final
validation is complete; both SD packages and managed emulator images are updated.
The user confirms all supplied hardware checks pass on both 6502 and Z80
(2026-12-01): CONTROLS movement/wheel/buttons/reset/exit, SAVE/reload and
INPUT Ctrl-C/retry. This bounded optimization is complete.
The [candidate manifest](OVERLAY_READ_MANIFEST.csv) identifies the binaries.

## Change and fixed-memory cost

An overlay has a 20-byte header. Reading its payload in successive 512-byte
requests from offset 20 made each request span two sectors. The loader now
reads at most 492 payload bytes first, then sector-aligned requests of at most
512 bytes, with an exact-length final read. It still captures input between
requests and during CRC work. Header/CPU/role/layout checks, exact EOF, CRC,
close-on-error and BSS publication rules are retained.

Remaining payload length and the current chunk limit are separate values.
The two-compiler fixture checks exact request lengths and payload/BSS guards
around 492- and 512-byte boundaries, short reads, I/O errors, CRC/EOF errors,
old versions, wrong CPU/role and mismatched layout tuples. Its input callback
also verifies that bounded reads retain capture checkpoints.

The fixed frontend shares repeated queue-loss handling and avoids storing
the header-read status across a capture call. The 6502 loader's chunk limit
uses two previously unused bytes in the existing scratch reservation. No
source/string/input capacities, buffers, banks, stack limits or ABI change.

| Fixed frontend | Accepted baseline | Aligned reader |
| --- | ---: | ---: |
| 6502 payload / BSS | 4352 / 510 bytes | 4326 / 510 bytes |
| 6502 remaining below $4000 | 2 bytes | 28 bytes |
| Z80 payload / BSS | 3626 / 640 bytes | 3643 / 640 bytes |
| Z80 remaining below $4000 | 598 bytes | 581 bytes |

BASIC.COM is the only changed shipped binary on either CPU. All overlays,
SYSTEM.BIN, VI and FWRITE remain byte-identical to the accepted baseline.
The private BASIC format remains 14; FWRITE/VI remain 12 and OS ABI 0x002E.

## Measured workloads

Existing emulator, unthrottled, simulated 10 MHz. Baseline package hashes match
INPUT_RETENTION_MANIFEST.csv; copies/maps are retained in
`output/tests/overlay-alignment/before`. Before timings are recorded in
INPUT_STACK_PERFORMANCE.md. After logs are `output/overlay-alignment-performance.log`.
These are simulated cycles, not physical elapsed-time measurements.

| CPU / workload | Before Mcycles | After Mcycles | SD reads before / after |
| --- | ---: | ---: | ---: |
| 6502 scalar RUN | 55.067 | 40.767 | 240 / 124 |
| 6502 array RUN | 67.066 | 53.066 | 236 / 122 |
| 6502 string RUN | 48.227 | 41.077 | 120 / 62 |
| 6502 functions RUN | 39.592 | 32.443 | 120 / 62 |
| 6502 warm three-PRINT | 5.763 | 5.763 | 0 / 0 |
| Z80 scalar RUN | 70.155 | 48.605 | 214 / 112 |
| Z80 array RUN | 84.255 | 63.555 | 206 / 108 |
| Z80 string RUN | 62.601 | 51.705 | 108 / 56 |
| Z80 functions RUN | 51.554 | 40.704 | 108 / 56 |
| Z80 warm three-PRINT | 7.725 | 7.726 | 0 / 0 |

Cold cases improve 15–26% on 6502 and 17–31% on Z80. SD reads fall about 48%.
Warm PRINT is unchanged within measurement granularity. Further warm bank-copy
and interpreter overhead remain ongoing work; this change targets cold loads.

## Hardware scope

The changed behavior is cold overlay loading on both CPUs. For an equivalent
loader-only patch, loading/running one example and repeating RUN warm is the
minimum physical check; boundary/fault coverage belongs to automation. The
CONTROLS, SAVE/reload and INPUT steps recorded below were broader historical
checks and are not inherited by subsequent loader optimizations.

## Validation and deployment

- `scripts/test/test_overlay_read.ps1`: both production compilers, boundary/fault fixture.
- `scripts/test/test_basic_release.ps1 -Machine 6502` and `-Machine z80`: frozen
  BASIC/SYSTEM packages, continuous 3000-report input at 80 Hz, overflow/recovery,
  Ctrl-C, SAVE/reload, maximum source, stack and all module-fault cases.
- `scripts/validation/validate_memory.ps1`: unchanged region/stack limits.
- Both VI builds are compared byte-for-byte with the accepted packages.

All 126 frozen guest cases pass (63 per CPU), including all 70 module-fault
cases. The [per-case results](OVERLAY_READ_RESULTS.csv) and manifest record
the candidate. Frozen copies/logs are under `output/tests/basic/release`:

- 6502: `239612ec3b3f411fbfea3d6f8f5a697e`.
- Z80: `a5e5344f2f5a4083bb83bd81774101b9`.

Both compiler fixtures pass 21 cases each, checking capture between reads as
well as exact chunk bounds. Existing memory gates pass. Observed minimum stack
margins stay at 145 bytes of 6502 C stack and 66 bytes of Z80 system stack;
6502 hardware-stack use reaches 84 bytes. These are samples, not a worst-case proof.

Both staged packages match all 18 manifest hashes, and both managed emulator
images are refreshed. Copy BASIC.COM from
`output/sd/<cpu>/OS` to OS on each board. The other seven matching files and
SYSTEM.BIN are unchanged. Run CONTROLS with continuous movement, Space reports,
wheel/button holds, R and Q; expect changing totals and zero loss. Repeat the
ARRAYS.BAS SAVE/reload and INPUT Ctrl-C/retry steps in
[the hardware guide](INPUT_STACK_PERFORMANCE.md#hardware-checks-passed-on-both-cpus-user-report-2026-11-30).
No ROM or ATtiny flash is needed. These checks passed on both systems by user
report on 2026-12-01, separately from the accepted baseline. Audio/PSG work
remains on hold.
