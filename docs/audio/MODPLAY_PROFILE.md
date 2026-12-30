# MODPLAY playback measurements

The four LEVEL bars show voice activity. They leave the sample data alone.
Use `MODPLAY file.mod /Q` to suppress the entire live panel. The same keys
still control playback. The normal player retains the panel, stereo rates
52 (6502) and 24 (Z80), and two-to-one sample averaging.

## What costs time

At 10 MHz, the generated four-voice STRESS case plays for 30.72 seconds,
or 307.2 million CPU cycles. The guest sends a volume-down key after 80,000
PCM bytes and checks the hardware volume, normal exit, restored audio state
and bank pool. Each run below had zero observed empty FIFO instruction
boundaries and matched the independent stereo byte count and hash.

| CPU | Build | Mixer cycles (millions) | File reads inside playback (millions) | Panel steps (millions) | Minimum FIFO bytes |
| --- | --- | ---: | ---: | ---: | ---: |
| 6502 | Original | 198.74 | 29.76 | 15.95 | 498 |
| 6502 | Reuse whole loops | 152.79 | 2.43 | 22.82 | 670 |
| 6502 | Reuse, /Q | 152.79 | 2.43 | 0 | 730 |
| 6502 | Reuse, original samples | 154.23 | 2.50 | 24.70 | 658 |
| Z80 | Original | 216.74 | 39.14 | 11.65 | 618 |
| Z80 | Reuse whole loops | 155.29 | 3.27 | 20.53 | 646 |
| Z80 | Reuse, /Q | 155.29 | 3.27 | 0 | 650 |
| Z80 | Reuse, original samples | 156.90 | 3.33 | 23.11 | 668 |

The native mixing spans alone used 129.0 million cycles on 6502 and 132.8
million on Z80 after cache reuse. Reads and spans overlap the mixer totals.
UI calls include idle polling while waiting for FIFO space. Those calls
increase when mixing finishes sooner. Skipping them removes 7.4% and 6.7%
of the playback cycle budget respectively, much of it during FIFO waits.
The volume key is one latency sample, measured to within 5,000 cycles.

In this fixture all four voices repeatedly traverse the same short loop.
Reusing a periodic cache saves 15% and 20% of the playback budget respectively.
Attacks, long samples and loops with a partial final cache period still need
refills. The original-sample builds retain all 256 bytes per instrument here
instead of averaging to 128. This increases source detail at the same output
clock. The signed 8-bit output, nearest-neighbor resampling, hard stereo pan
and 17 voice gain levels still limit fidelity.

## Rate trials with the panel on

Each row uses the optimized mixer and two-to-one preparation. The cycle
columns are the longest observed mixer call and underlying resource read.
The FIFO minimum is sampled during active playback, excluding final drain.

| CPU | VERA rate | Stereo frames/s | Minimum bytes | Mix cycles | Read cycles | Volume response (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 6502 | 52 | 19,836 | 670 | 111,104 | 6,756 | 11.6 |
| 6502 | 53 | 20,218 | 588 | 111,102 | 6,756 | 34.5 |
| 6502 | 54 | 20,599 | 652 | 111,100 | 6,756 | 0.9 |
| Z80 | 24 | 9,155 | 646 | 186,426 | 9,300 | 24.6 |
| Z80 | 25 | 9,537 | 568 | 190,442 | 9,300 | 15.8 |
| Z80 | 26 | 9,918 | 686 | 190,944 | 9,300 | 13.1 |

These first two increments per CPU used a short cached loop. See the
[extended measurements](#rate-and-source-detail-review) for the sweep,
cache refills and file limits.

## Footprint

| CPU | Preparation | COM bytes | BSS bytes | Stack used / remaining |
| --- | --- | ---: | ---: | --- |
| 6502 | 2:1 | 18,990 | 543 | Software 269 / 243, hardware total 62 |
| 6502 | Original | 18,184 | 543 | Software 269 / 243, hardware total 62 |
| Z80 | 2:1 | 17,706 | 545 | 303 / 417 |
| Z80 | Original | 16,924 | 545 | 303 / 417 |

The Z80 map reserves two runtime error bytes before the 543 bytes of compiler
BSS. The totals above count both. The stack samples include setup and exit.

Both builds load the complete file before preparation. STRESS fits in one
16 KiB bank in either mode. See the [maximum-file comparison](#memory-and-source-detail) for
measured playback sizes after preparation.

## Rate and source detail review

The clock sweep varies the VERA rate at 10 MHz. All trials use the panel
and a volume key. A passing run must finish 30.72 seconds, emit the exact
reference byte count and hash, keep both stereo channels enabled, respond
to the key, avoid an empty FIFO, restore audio state and free the bank pool.
Each hash covers submitted PCM. Physical listening is a separate check.

The second workload, `-Refill`, repeats the same test data in a 32 KiB loop.
The four voices must now fetch new 256-byte blocks as their phases advance.
The original PCM reference still applies because the waveform repeats every
32 source bytes. Silent, unused instruments fill the file to 262,140 bytes.
This also stresses loading, preparation and trimming at the limit.

### Clock sweep

Keep stereo at rate 52 on 6502 and 24 on Z80. The panel and controls fit
at those clocks with both loop sizes and sample preparations. The faster
settings below are emulator limits for one cached loop. The long-loop
measurements show why that distinction matters.

| CPU | Rate | Frames/s | Minimum FIFO bytes | Reserve (ms) | Volume response (ms) | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| 6502 | 52 | 19,836 | 670 | 16.89 | 11.6 | Shipping |
| 6502 | 85 | 32,425 | 180 | 2.78 | 27.1 | Last pass before the first drain |
| 6502 | 86 | 32,806 | 0 | 0 | 11.0 | Underrun |
| Z80 | 24 | 9,155 | 646 | 35.28 | 24.6 | Shipping |
| Z80 | 39 | 14,877 | 274 | 9.21 | 16.5 | Last pass before the first drain |
| Z80 | 40 | 15,259 | 0 | 0 | No response | Underrun |

Every integer rate from 52 through 92 on 6502 and 24 through 43 on Z80
was tested. The 6502 drained at 86 and 87, finished at 88 and 89 with
only 36 and 44 bytes left at the low points, then drained at 90 through
92. At 90 and 91 the volume key took 125.4 and 370.4 ms. On Z80, 40
through 43 all drained. A zero key time in an interrupted run means the
key never took effect before exit. The slowest observed key response
among completed runs was 39.2 ms on 6502 and 40.4 ms on Z80.

The [67 guest measurements](MODPLAY_SWEEP.csv) include the nine failed
runs. Their byte counts, hashes and cycle totals cover only the prefix
before the player stopped. All 58 completed runs matched the independent
reference. Rate trials use `stress`, shift 1. Repeat each shipping rate
with shift 0 and both `refill` shifts for the source comparison. The script
reports an error when the guest underruns. Save the MODPROFILE line and
serial error to identify the failed trial.

### Refill cost at the shipping rates

Each complete run has 307.2 million playback cycles. Mixer time includes
both native spans and nested file reads. Each maximum is the longest
observed call of that type, in CPU cycles. The key and preparation columns
are milliseconds at 10 MHz. Preparation excludes loading.

| CPU | Shift | Mixer % | Longest mix | Longest read | Minimum FIFO bytes | Key ms | Prepare ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 6502 | 1 | 62.8 | 103,453 | 10,864 | 586 | 28.4 | 18,048.6 |
| 6502 | 0 | 76.4 | 105,568 | 10,867 | 490 | 9.3 | 0.15 |
| Z80 | 1 | 67.9 | 177,639 | 15,316 | 644 | 16.7 | 11,984.0 |
| Z80 | 0 | 85.9 | 199,699 | 15,316 | 536 | 1.5 | 0.30 |

At the shipping rates, the short-loop voice spans alone cost 128.96 and
132.84 million cycles on 6502 and Z80. Their work is essentially unchanged
between the two loop lengths. With full samples, long-loop reads take
70.80 and 87.67 million cycles. Those costs arise while fetching song data
from banked RAM. The loader closes the SD file before playback.

In the CSV, `fifo_min` is bytes during active playback. `empty` counts
instruction boundaries with an empty FIFO. `key_cycles`, the four maxima,
and the totals for mixing, spans, reads, UI and preparation are CPU cycles.
Memory columns are bytes. Stack columns show 6502 software usage, total
hardware usage and Z80 depth below entry SP, respectively. Unused CPU fields
are blank.

### Memory and source detail

Both builds on each CPU took the entire 262,140-byte input, the same size
as the four-object load limit. Preparation takes place after loading. At
peak this takes 16 song banks regardless of the shift. The header and one
pattern occupy 2,108 bytes. Pair averaging reduces the other 260,032 bytes
to 130,016 bytes, leaving 132,124 bytes in nine banks. Keeping every byte
uses all 16 banks throughout playback. For a short file both variants fit
in one bank. The hash for a given CPU and preparation matches between the
short and long loops, even when refilling across the bank window.

Full detail saves 806 COM bytes on 6502 and 782 on Z80 because it omits the
filter and compaction pass. It saves preparation time too. The tradeoff is
more frequent cache fills. On Z80, the original-length loop at rate 24
raises the time inside the mixer from 208.48 to 263.75 million cycles.
Of that total, file access grows from 45.36 to 87.67 million cycles. The
same Z80 full-detail build on the short loop only spends 3.33 million
cycles in file access. This dependence on the active instrument argues
for optimizing the voice caches and native mixer first.

### Interpreting the results

Stereo frames per second equal `25,000,000 * rate / 65,536`.
One stereo frame consumes two FIFO bytes. Convert the observed minimum to
milliseconds by multiplying by 1,000 and dividing by twice the frame rate.
The FIFO minimum is the smallest reserve actually seen. It does not predict
a worst case across every phase, pattern, effect or instrument. The volume
measurement samples a single injected key at 5,000-cycle intervals (0.5 ms).

Changing the clock alters the output sample grid. Changing preparation
controls how much source data reaches the mixer at that clock. Shift 1
averages adjacent signed bytes and halves the loop offsets, lengths and
pitch factor. Shift 0 retains the original bytes and loop coordinates.
Both modes still round the phase step to Q8, select the nearest sample,
quantize voice gain to 17 levels and write signed 8-bit stereo. They do
not interpolate or change the DAC resolution. Comparing their hashes to
their respective references tests those differences without assuming
the two streams should match each other.

## Reproduce

Build the emulator, OS, ROM and MODPLAY overlays first. From the repository
root run one profile per command, using either CPU. The driver puts each
executable and symbol map under `output/tests/mod-profile` and uses a private
guest card with generated fixtures. Use the accepted rate for the detail
and panel comparisons. Increment the rate independently for each CPU.

```powershell
./scripts/performance/profile_modplay.ps1 -Machine 6502
./scripts/performance/profile_modplay.ps1 -Machine 6502 -Quiet
./scripts/performance/profile_modplay.ps1 -Machine z80 -Shift 0
./scripts/performance/profile_modplay.ps1 -Machine z80 -Rate 25
./scripts/performance/profile_modplay.ps1 -Machine 6502 -Refill
./scripts/performance/profile_modplay.ps1 -Machine z80 -Refill -Shift 0
```

The independent reference evaluates retriggers, Q8 pitch, signed averaging,
stereo routing and the hash of all submitted bytes. A FIFO failure can
coexist with correct output bytes. The driver checks both separately.
