# BENCH: bounded raw workload counters

2026-12-06 counter correction: file bytes/reads and directory entries are checked
32-bit totals, printed through the existing app-linked decimal formatter. Values
no longer wrap at 65536. Overflow beyond 4294967295 reports `BENCH: counter limit`
and exits unsuccessfully after closing the iterator/handle and stopping the marker.

```text
BENCH BLOCK [lba] [count]
BENCH FILE <file> [reps]
BENCH DIR [path] [reps]
BENCH MATH [loops]
```

Optional integers retain the shared decimal/$-hex parser and 16-bit input range.
Block count and file/directory repetitions must be nonzero. A block range must
stay within LBA 0..65535: `BENCH BLOCK 65535 1` is valid; count 2 is rejected before
any block I/O. Defaults remain one sector/repetition and 1000 math loops.

File `reads` counts nonempty successful read calls, not physical SD operations.
Bytes/reads/entries include all repetitions. Math's sink and arithmetic deliberately
remain modulo 65536: this is the workload being measured, not a transfer total.
The existing UART/LED marker brackets execution; BENCH does not supply elapsed
time or throughput. SIEVE remains the supported CPU/crystal comparison workload.
Counter bookkeeping has changed, so identify binary versions when comparing
marker durations; no speed-improvement claim is made for the wider accounting.

## Validation and deployment

Both compiler targets pass a focused fixture using the actual command bodies:
80000 bytes, 70000 directory entries, 32-bit maximum/refusal, empty files,
read-error/abort cleanup, last-LBA success and wrapping-range rejection.
Both native guest runs report `2 reps 158 reads 80000 bytes` for a generated
40000-byte file and reject the wrapping block range. Memory gates pass.

The fixtures reuse the existing runner, formatter, OS parser and marker helpers.
Run `tests/basic/smoke.ps1 -Case bench-wide` for the native case; the compiler
fixture's arguments are registered in `scripts/test/test_control.ps1`. Local logs:
`output/logs/bench-wide-{test,guest,build,memory}.log`. Historical tests are not
repeated. Only BENCH.COM changes; both SD trees and managed images are refreshed.
No ROM, ABI, SD driver or hardware marker changes; no new manual check is required.
