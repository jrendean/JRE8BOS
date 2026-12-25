# Warm BASIC bank-copy and interpreter profile

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

Measured 2026-12-01 against commit `291f4d2`, both CPUs at simulated 10 MHz,
IRQ disconnected. This milestone adds host-only measurements; production BASIC,
overlays and SYSTEM are unchanged. Audio/PSG work remains on hold.

## Results

Each warm RUN repeats its preceding cold RUN without editing the program.
Every warm case asserts its result and zero SD reads. RUN still initializes
variables, arrays and strings; these are application timings, not isolated
arithmetic instruction benchmarks. PRINT is the existing immediate three-PRINT
case. Device RUN covers graphics only, including screen setup and teardown.

| Workload | 6502 warm cycles, millions | Z80 warm cycles, millions | 6502 cached bank service | Z80 cached bank service |
|---|---:|---:|---:|---:|
| Scalar loop, 20 iterations | 9.880 | 13.351 | 71.7% | 43.1% |
| Numeric array | 22.516 | 29.546 | 91.5% | 55.7% |
| String mutation | 25.969 | 34.304 | 90.4% | 55.1% |
| LEN preparation | 17.079 | 22.775 | 89.5% | 54.6% |
| Three PRINT statements | 5.763 | 7.725 | 75.5% | 45.1% |
| Graphics device loop | 37.616 | 63.045 | 40.0% | 19.4% |

Divide millions of cycles by ten for seconds at 10 MHz. Z80 warm language
cases take about 31–35% more cycles than 6502 with these production compilers
and packages. This does not establish a general processor speed ratio.

Cached bank service is the resident object read/write service called inside
module snapshot/restore scopes. Its time excludes surrounding frontend loops,
the Z80's second copy from its flat bounce buffer, and input capture.
For warm arrays, that surrounding cache code adds 1.8% on 6502 and 18.8% on
Z80. Input capture adds another 2.8% and 21.3%, respectively. These input
measurements have no injected device traffic; they include empty queue checks.

The scalar case makes 153 cached bank-service calls on 6502 versus 700 on Z80;
arrays make 443 versus 2000. The 6502 frontend restores up to 512 bytes per
request; Z80 restores through its 96-byte fixed buffer. Warm string execution
reads 254,470 mapped bytes on 6502 and 220,297 on Z80, despite its tiny source.
Repeated copying of modules is the main language-workload cost.

Tracked expression and preparation scopes together account for about 0.5–4.8%
of warm language cases. Ordinary data bank service is separate from cached
module service and is much smaller. Unclassified time includes statement
dispatch, lexical work, runtime helpers, console/shell activity and UART waits;
it must not all be called interpreter overhead. Graphics leaves 54.0%/63.8%
unclassified, so these results do not identify its specific hot functions.

## Next experiments, in order

The first experiment is now implemented and passes automated acceptance; see
[the Z80 restore-buffer results and hardware checks](BASIC_RESTORE_BUFFER.md).
The baseline measurements in this document remain unchanged.

1. Measure a larger Z80 frontend transfer buffer against the existing 96 bytes.
   There are 581 frontend bytes free, making a bounded C experiment practical.
   Measure code/BSS growth and stack before choosing a size; preserve input
   service intervals and retention. Do not enlarge the nearly full 6502
   frontend or its resident bounce buffer by analogy.
2. Profile and simplify the existing 6502 resident bank-copy C loop, retaining
   its 16-byte resident buffer and bank/flat mapping behavior. The measured
   service scope includes validation, mapping, loop control and byte copies;
   this profile does not separate those subcosts yet. Shared callers benefit
   if this service becomes cheaper.
3. Reduce unnecessary module transitions in shared C, especially repeated
   preparation/string/memory requests. This can avoid whole-payload copies on
   both CPUs. Preserve evaluation order, errors and Ctrl-C/input checkpoints.
   Arithmetic parser rewrites and compression are lower priority until a
   measured candidate beats these copy costs within existing memory limits.

These are proposed experiments, not delivered speedups. Existing source,
string, bank, writer workspace and stack limits remain the acceptance gates.
No new assembly implementation is introduced.

## Reproduction and verification

Build the guest harness as described in [the test guide](../../../tests/basic/README.md),
then run:

```powershell
.\scripts\performance\profile_basic.ps1 -Warm -IncludeDevice -Label warm-current
```

Use `-Executable` for an alternate host harness. A supplied `-BasicRoot` must
contain matching BASIC packages, `basic-build/*.map`, and resident maps
(`6502/sys.map`, `z80/system.map`). The existing emulator trace hook counts
exclusive scopes and completed mapped RAM reads/writes; no guest hooks or
emulator models change. Cached bank-service calls are split from other resident
bank-service calls by their parent scope. Scope call counts include wrappers
and are not a count of unique module transitions. Mapped bytes count all bank
traffic, not only cached payloads.

All 22 workload rows pass result checks and exact cycle conservation. All ten
warm RUNs perform zero SD reads. Repeating the four guest cases with profiling
disabled produces identical cycles and SD reads for every workload. All 18
production binary hashes match [the accepted manifest](OVERLAY_READ_MANIFEST.csv).
The host harness builds with MSVC `/W4 /WX`. Detailed counters are retained in
[BASIC_WARM_PROFILE.csv](BASIC_WARM_PROFILE.csv); local logs use the label
`warm-final` under `output/tests/basic/performance`.

No SD update, firmware flash or new hardware test is needed for this profiling
milestone. Performance improvements will require their own validation.
