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

These are the first two increments on each CPU. The limit for general
playback remains open. A loop that fits perfectly in a voice cache favors
this optimization. Check refill-heavy patterns, control latency, physical
listening and memory pressure before promoting a new clock or sample format.

## Footprint

| CPU | Preparation | COM bytes | BSS bytes | Stack used / remaining |
| --- | --- | ---: | ---: | --- |
| 6502 | 2:1 | 18,990 | 543 | Software 269 / 243, hardware total 62 |
| 6502 | Original | 18,184 | 543 | Software 269 / 243, hardware total 62 |
| Z80 | 2:1 | 17,706 | 543 | 303 / 417 |
| Z80 | Original | 16,924 | 543 | 303 / 417 |

Both builds load the complete file before preparation. STRESS fits in one
16 KiB bank in either mode. The loader's 262,140-byte ceiling and peak of
four 65,535-byte objects (16 banks) therefore apply to both. Filtering can
release tail banks during playback. Retaining all sample bytes gives up
that saving. The ceiling follows from the loader layout. The timed run
exercises a small module.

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
```

The independent reference evaluates retriggers, Q8 pitch, signed averaging,
stereo routing and the hash of all submitted bytes. A FIFO failure can
coexist with correct output bytes. The driver checks both separately.
