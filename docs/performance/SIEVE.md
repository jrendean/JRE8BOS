# SIEVE: CPU and compiler benchmark

Implemented 2026-12-04 against `e2a1e91`. Correctness and guest timing checks
pass in the existing emulator; the baseline physical comparison matches exactly on both boards by user transcript (2026-12-04). Shared standard
C and complete 65C02/Z80 assembly passes have the same C interface. No resident
ABI, ROM or emulator device implementation changes are required.

## One command on each board

Copy only `output/sd/<cpu>/DIAG/SIEVE.COM` to `UTILS` on that SD card. Keep the
current accepted SYSTEM. Run:

```text
SIEVE
```

It runs C, assembly, C and assembly automatically, then exits. At 10 MHz expect
roughly 20–25 seconds total. Copy the header and four result lines back, naming
the board and actual CPU clock/crystal. No batch file, repeated commands or
stopwatch is needed. Ctrl-C cancels; no extra manual cancellation test is required.

Accepted **baseline** profile at configured 10 MHz; emulator and physical counts match:

| Board | C1 / C2 frames | ASM1 / ASM2 frames |
| --- | --- | --- |
| 6502 | 514 / 514 | 159 / 159 |
| Z80 | 329 / 329 | 228 / 228 |

Every line should say `primes=1028 ... OK`. Fewer frames mean less elapsed time
for the same work. A physical difference is evidence to investigate, not
automatically a CPU-core error. The user supplied both repeated C/assembly pairs on both boards (2026-12-04); this bounded physical check is complete. No repeat is requested. Speed-profile physical checks and crystal changes are not covered.

Optional `SIEVE 64` doubles passes per result for finer timing; range 1..256,
default 32. Compare equal pass counts and profiles. The repeated rows expose
variability. `FAIL` means count or clock validation failed, not a usable score.

## Workload and timing scope

Each pass initializes 4096 byte flags, marks composites and counts 1028 primes
below 8192. Index i represents odd number 2*i+1; index zero is unused and prime
2 is counted separately. Odd factors 3..89 strike from p*p with index stride p.
C uses multiplication; native kernels advance successive odd squares using
their differences. Bounds, representation and work are otherwise identical.
No allocation, file I/O, banked storage or precomputed prime table is used.

Timing includes initialization, marking, counting, kernel dispatch, repeated
count verification and cooperative timer/cancellation checkpoints. It excludes
loading, synchronization and result printing. Each kernel checks in at most
every 32 byte operations, plus bounded factor setup. This is an **instrumented
application benchmark**, not a pure arithmetic or frequency measurement.
Checkpoint/call costs differ by architecture and are included.

The 65C02 kernel uses private BSS and restores compiler scratch-pointer/register
state around C callbacks. Z80 keeps its checkpoint budget in B, preserves IX
and saves live main registers around callbacks; IY and alternate registers are
unused. All bitmap accesses are ordinary RAM. Every pass explicitly resets
state, including cached bare COM launches. Existing shared VERA/frame, input
and BENCH marker helpers own peripheral policy; native kernels contain none.

## VSYNC is a stopwatch, not a throttle

The utility synchronizes once per result, then runs continuously. It polls the
latched VSYNC bit; it never waits for a frame between operations or passes.
No IRQ wiring is needed. Only VSYNC is acknowledged, preserving unrelated bits.
Elapsed time does not come from an assumed CPU MHz.

- Resolution is one video frame. Increase passes for finer timing instead of
  adjusting emulator speed to hide a small discrepancy.
- A latch cannot count multiple missed frames. Guest tests measure the longest
  polling gap and compare counted edges with the device's independent total.
  Baseline is checked at 1, 10 and 20 MHz on each CPU. New ports, slower clocks
  or changed kernels need their own polling-gap validation.
- Polling adds overhead. C results measure CPU **and compiler code generation**;
  assembly measures this implementation plus common support, not a universal
  architecture ranking. Compare like-for-like profiles and actual CPU clocks.
- VERA must have a working video clock. The reused BENCH UART OUT1 marker also
  brackets each interval for optional scope/logic-analyzer measurement and
  restores its previous MCR bits; OUT1 must initially be low to see pulse edges.
  Future boards without VERA need another
  independent timer/backend or an externally timed build. This executable
  reports a clock failure instead of an unverified score.

The current emulator uses 25 MHz/(800*525): one frame per 16.8 ms. Record the
physical VERA mode/firmware and clock before converting frames to seconds; do
not assume exactly 60 Hz. Equal frame clocks allow direct frame-count comparison.
SIEVE cannot identify the installed CPU crystal. A stopped-clock watchdog is
bounded in polling checkpoints, so its detection latency varies with CPU speed.

## App-specific compiler profiles

The baseline matches repository defaults. The speed preset changes only SIEVE,
including its common C support, not SYSTEM or other apps:

| Profile | cc65 flags | z88dk/SDCC flags |
| --- | --- | --- |
| baseline | `-Os` | `-SO3 --opt-code-size` |
| speed | `-Oirs --codesize 200` | `-SO3 --opt-code-speed` |

cc65's `-Os` enables optimization/known-function inlining; it is not GCC's size
flag. Both Z80 profiles also retain the low-DATA section option. Local versions:
cl65 V2.19 Git cc3c40c; zcc v23854-4d530b6eb7-20251002. Record compiler versions,
full flags and binary hashes along with CPU clocks.

```powershell
make app_6502_SIEVE app_z80_SIEVE
make app_6502_SIEVE app_z80_SIEVE OUTDIR=output/experiments/sieve-speed SIEVE_PROFILE=speed
./scripts/test/test_sieve.ps1 -Guest -Profile speed

# Individual overrides get a custom label; keep experiments separate.
make app_6502_SIEVE OUTDIR=output/sieve-custom SIEVE_CC65_FLAGS="-Oirs --codesize 300"
make app_z80_SIEVE OUTDIR=output/sieve-custom SIEVE_Z80_FLAGS="-SO2 --opt-code-speed"
```

Custom flags need correctness, timing and memory validation too. The shared
fixture runner accepts `-Cc65Options` and `-Z80CodeGoal` for matching experiments;
the SIEVE runner covers both named presets. Do not compare an overwritten
binary with an old profile label/hash.

Measured speed-profile frames at 10 MHz: 6502 C **405 versus 514** (about 21%
less time), Z80 C **321 versus 329** (about 2%). Assembly also changes slightly
because common C timer/dispatch code is recompiled: 160 versus 159 on 6502,
220 versus 228 on Z80. These support targeted compiler experiments elsewhere,
not a wholesale flag change: gains are workload-specific and larger code can
overflow constrained apps/overlays. The first physical comparison uses baseline.

## Attribution and human source map

Conceptual inspiration: [PlummersSoftwareLLC/Primes](https://github.com/PlummersSoftwareLLC/Primes),
Dave Plummer's software drag race and its contributors. Its
[README](https://github.com/PlummersSoftwareLLC/Primes/blob/drag-race/README.md)
describes Eratosthenes implementations in many languages. Its
[submission rules](https://github.com/PlummersSoftwareLLC/Primes/blob/drag-race/CONTRIBUTING.md#rules)
use one million and a timed run. This smaller, fixed-work, instrumented adaptation
is not an upstream submission or directly comparable leaderboard score.

The C and assembly here were independently written; no upstream implementation
was copied/vendored. Do not invent a source revision or license ownership for
conceptual inspiration. Any later code reuse requires its actual author,
revision, license and notices. The repository-wide attribution audit remains open.

- `src/apps/diag/app_sieve.c/.h`: standard C, bitmap and kernel/checkpoint contract.
- `src/platform/{6502,z80}/app/sieve_*`: native passes, register preservation
  and odd-square recurrence; private implementation behind a C API.
- `src/apps/diag/sieve.c`: shared lifecycle, timing, count checks and compact output.
- `tests/sieve/model_test.c`: independent trial-division oracle for every bitmap
  entry, prime count, cancellation in all phases and repeated native passes.
- `tests/sieve/guest.inc`: existing emulator APIs; cycle totals, independent
  frame totals, longest polling gap, cached launches, invalid arguments,
  halted-clock failure and Ctrl-C cleanup. Observer arming ignores stale COM RAM.

## Reproduce and interpret discrepancies

Rerun this comparison when a CPU/board is added, its crystal changes, or emulator
CPU, bus, wait-state or timer behavior changes. Preserve previous observations
with their compiler profiles/hashes. Request only the one command on affected
physical boards; unchanged boards do not inherit another test obligation.

```powershell
./scripts/test/test_sieve.ps1 -Guest
./scripts/test/test_sieve.ps1 -Guest -ClockHz 1000000
./scripts/test/test_sieve.ps1 -Guest -ClockHz 20000000
./scripts/validation/validate_memory.ps1 -Platform all -AppComs SIEVE.COM
```

Host tests run unthrottled; host wall time is not a board measurement.
[Results](SIEVE_RESULTS.csv) retain cycles, frames and physical status;
[manifest](SIEVE_MANIFEST.csv) records profiles, flags, footprints and hashes.
Detailed logs stay under output.

The baseline transcripts match all eight reported frame counts exactly: C/ASM
514/159 on 6502 and 329/228 on Z80, repeated twice. This validates this
workload's aggregate timing to frame resolution at the established board clocks;
it is not full CPU/device conformance or a direct oscillator measurement. No
emulator timing correction is warranted from these results.

For a discrepancy, compare identical hashes/profile, passes, actual CPU clock,
VERA mode/frame clock and repeatability first. Then investigate instruction/bus
timing, memory wait states and timer/input overhead. C-versus-assembly results
help separate compiler effects. Do not globally scale a CPU model to fit one
workload. Emulator tuning is a later scoped investigation after physical data.
