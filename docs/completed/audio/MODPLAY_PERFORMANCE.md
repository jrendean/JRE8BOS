# MOD playback: performance and memory

## Accepted PCM scrub

The [dedicated PCM review](PCM_PERFORMANCE.md) supersedes the deployment rates
and footprint below: **19836 Hz stereo on 6502, 9155 Hz on Z80**. Both full
BLADERAV/TAKME emulator runs pass; the user confirms the scoped physical checks pass on both systems (2026-12-04). The
following effects/display review and measurements describe the hardware-accepted
`73612e0` batch or earlier builds. Do not carry their old hardware acceptance
forward beyond its scope or repeat historical checklists cumulatively.

## Effects, live display and optimization review, 2026-12-04

Hardware status for that batch: both change-specific checks in
[MODPLAY](../../audio/MODPLAY.md) passed on both systems by user report (2026-12-04). The accepted stereo baseline is e42898f; dated evidence
below belongs to that baseline or earlier builds. The complete
[optimization review](MODPLAY_OPTIMIZATION.md) records coverage, accepted and
rejected changes, assembly rationale and the future background-game budget.

That player retains rates 32/16 (12207/6104 Hz stereo), adds 3/4/EA/EB/EE
and the live text panel, and retains the original PROBE hashes D4169492/83CF5B26.
No output-rate reduction or emulator device change is used to make the corpus fit.
The 6502 COM shrinks from 20237 to 20019 bytes; Z80 grows from 17659 to 18393
because its faster complete signed maps deliberately spend more RAM than the
half-map experiment. Total volume-table storage is 1408/2816 bytes, both below
the old 4096. Preparation reuses a voice cache instead of retaining 128 bytes.
The 6502 guard margin rises from 515 to 631 bytes; the mandatory limit stays 512.

The initial combined implementation underruns on BLADERAV and in TAKME's late
passage. Larger 128-frame blocks reduce shared C setup frequency. Both native
spans use exact power-of-two shift paths; remaining gains use signed maps,
with a negative-sample correction only on the constrained 6502. Short-loop
cache repetition doubles an already cached span with nonoverlapping copies.
Per-sample finetune factors avoid another divide during each modulated tick;
tick effects with no ongoing work skip dispatch. These changes retain the
portable gain/phase/output oracles.

The decisive 6502 improvement is shared resident bank reads: requests up to
256 bytes into buffers wholly below $4000 skip sixteen-byte bounce iterations.
The old path remains for other buffers/lengths. The expanded tests additionally
found a Z80 compiler error in object EOF clipping; one observable available-
length value now preserves the high-byte comparison and shares the validation
calculation. SYSTEM.BIN changes on both CPUs, without an ABI version change.

UI work is bounded by both FIFO state and coalescing VSYNC grants, not just a
nominal refresh period. At most one field/four characters is written per grant;
unchanged fields do no VERA writes. The 18-field scan runs at roughly 3 Hz when
the audio loop has idle time. Order/row describe queued rendering, and bars
sample a cached amplitude scaled by volume; neither is sample-accurate audible
position nor a peak/RMS level. Display activity has lower priority than audio.

Evidence is recorded in MODPLAY_RESULTS.csv and output/modplay-release-*.log.
Additional-corpus checks are 30-second previews unless a natural end is reached;
the full BLADERAV and TAKME checks cover their complete songs separately.
The isolated final preparation review saves 13.9%/20.1% of preparation cycles
on 6502/Z80, using the same BLADERAV bytes and corrected SYSTEM on both sides;
the optimization review retains the exact counts. Full BLADERAV has no FIFO
empties, with minimum reserves 618/366 bytes at the unchanged stereo rates.

Historical baseline: commit 09e05ee, hardware-accepted low-rate proof. The mono
quality pass below is committed as 64dacd6. The current stereo candidate is
documented in the next section; its focused hardware batch is accepted on both
systems (2026-12-04).
Mono pass:
OS ABI 002F, shared C refactoring, native mixer spans on both CPUs and two-to-one
sample preparation. Corrected full-song TAKME playback/natural completion is
hardware-accepted on both CPUs (2026-12-04). Emulator checks alone
are not hardware acceptance. See [deployment/checks](../../audio/MODPLAY.md) and
[results](../../audio/MODPLAY_RESULTS.csv).

## Stereo and higher-rate candidate, 2026-12-04

Both CPUs complete the entire roughly 264.56-second TAKME song in the unchanged
10 MHz emulator with no FIFO empties or full writes:

| CPU | Accepted mono | Stereo candidate | Minimum FIFO reserve | PROBE PCM hash |
| --- | ---: | ---: | ---: | --- |
| 6502 | 9155 Hz | 12207 Hz | 522 bytes | D4169492 |
| Z80 | 4578 Hz | 6104 Hz | 730 bytes | 83CF5B26 |

Each frame rate rises by one third; stereo doubles bytes per frame, for about
2.67 times the prior output byte rate. PROBE produces 175780/87890 bytes on
6502/Z80 respectively, matching a complete portable C render on both production
compilers. Independent stereo fixtures check changing volumes, signed extrema,
phase/loops, guards and each voice's left/right isolation; native guest PAN
checks L,R,R,L output with a rational-time oracle. Full song evidence:
output/modplay-stereo-full-song.log. Regression/portable evidence:
output/modplay-stereo-acceptance.log and modplay-stereo-portable-acceptance.log.
Physical stereo acceptance is separately recorded from emulator evidence:
Z80 PAN/cached-launch correction and 6502 stereo are user-confirmed. The
bounded hardware batch is closed; reproduction steps remain in MODPLAY.md. Rates are not guarantees for arbitrary modules or games.

The mixer still processes each source voice once. With APP_PCM_CHANNELS=2 it
accumulates voices 0/3 into the left plane and 1/2 into the right, then a thin
writer interleaves L,R into VERA. Each side sums two -64..63 contributions,
retaining signed 8-bit headroom. The 17 quantized volume levels remain unchanged.
The RAM-only mixing span and its portable/native parity contract are unchanged;
no per-sample stride branch, second decode pass or interleave buffer is added.

The initial C output transport could not sustain the 6502 target rate even on
PROBE (output/modplay-stereo-c-probe.log). The corresponding Z80 C writer also
underruns at the target rate (output/modplay-stereo-c-z80-probe.log). Both native
writers complete the same probe with the reference hash. Native bulk writers replace repeated
C bus calls while preserving the shared C signature and space policy. The
6502 writer accepts cc65 fastcall arguments, consumes the stacked pointer and
uses indexed RAM reads plus unindexed PCM stores. The Z80 writer uses the z88dk
SDCC stack ABI and low-byte-decoded PCM port, preserving IX/IY and alternate
registers. Zero frames perform no I/O. Caller owns space for both bytes of each
frame; these writers do not poll, allocate, map banks or own PCM lifecycle.
Keep app_pcm_planar.c as the portable fallback/reference; a new CPU must measure
its sustainable rate rather than inherit these native defaults.

The shared FIFO-credit policy counts frames. Credit starts as zero BSS on
every launch, including cached launches. The first fill safely reserves 1536
stereo frames while PCM is stopped; later fills reserve 1536 frames after
AFLOW. Playback starts after at least 1536 queued frames. Block size remains 96 frames. Parsing
arguments and audio rendering share a union because their lifetimes do not
overlap; a three-pointer argv retains rejection of extra arguments. Preparation
and sample bank reclamation are unchanged. The 512-byte memory guard remains
mandatory (6502 has 515 bytes before the guard). Stereo COM sizes are 20237
bytes on 6502 and 17659 on Z80, versus 20209/17626 for the accepted mono build.
No emulator/OS/ROM changes are required for stereo.

Mono remains the SDK default. APP_PCM_CHANNELS must agree across the producer,
mixer and PCM ownership code; MODPLAY's build explicitly selects 2. Raw byte
transport remains distinct from the planar frame-count transport. The following
measurements describe the earlier stereo baseline, before the current effects/
display review. Panning preferences/crossfeed, interpolation and streaming remain
future work.
### Cached launch regression

The first stereo hardware sequence exposed retained FIFO credit across bare
MODPLAY launches. Before the fix, the exact PAN/TAKME sequence fails on Z80 in
output/modplay-warm-before.log; passing tests had used qualified app paths and
intervening BANK commands, which bypassed/replaced the cache. The counter now
uses startup-cleared BSS, and the ordinary refill path grants initial credit
even before playback starts. No OS cache policy, mixer or rate change is needed.
Both CPUs pass warm PAN/TAKME/PAN including cancellation in
output/modplay-warm-acceptance.log, unchanged reference hashes in
output/modplay-warm-reference.log and memory gates in modplay-warm-memory.log.
The earlier full-song rate evidence is retained; this fix targets launch state.
The user confirms the corrected Z80 hardware relaunch works and subsequently
confirms 6502 stereo too (2026-12-04). This closes the bounded hardware batch;
individual track details not stated by the user are not inferred.
## Mono quality pass measurements (64dacd6)

All profiles use the unchanged emulator core at 10 MHz and the same original
7.2-second four-voice PROBE. Intermediate profiles isolate the kernel benefit:

| CPU | C checkpoint rate | C mix cycles | Native checkpoint cycles | Reduction |
| --- | ---: | ---: | ---: | ---: |
| 6502 | 6,104 Hz | 49,279,734 | 28,554,939 | 42% |
| Z80 | 3,433 Hz | 59,329,480 | 34,866,525 | 41% |

These checkpoints both used quarter-sized prepared samples and produced the
same complete output hashes (6502 6A62089A; Z80 B7C454AD). The native pass also
made silent volume implicit. This measures the app-level pass, not an isolated
instruction benchmark. Logs: output/modplay-high-probe.log and
output/modplay-span-native-profile.log.

The final profile spends the recovered capacity on higher rates and twice as
much retained sample detail. Q8 pitch steps now round to nearest, and unchanged
notes avoid redundant pitch division; arpeggio reset behavior is covered.

| CPU | Original rate | Final rate | Final PCM bytes | Final hash |
| --- | ---: | ---: | ---: | --- |
| 6502 | 3,052 Hz | 9,155 Hz | 65,917 | C958C5C9 |
| Z80 | 2,289 Hz | 4,578 Hz | 32,958 | A9847260 |

The complete portable C renderer matches those final hashes on both production
compilers. Native/C span parity covers 720 cases per CPU, including mute,
fractional phase, maximum step, wrap boundaries and output guards. Full guest
acceptance covers a 30.72-second four-voice fixture, complete small corpus songs,
30 seconds of each larger song, cancellation, errors, stack and bank cleanup.
No FIFO-empty observations occurred during these sustained accepted runs.
See output/modplay-release-acceptance.log; FAT wide-position fixtures and OS
channel regression also pass. Inclusive mix/read/tick buckets overlap and must
not be added as separate CPU costs. This is measured workload capacity, not a
worst-case guarantee for arbitrary modules or concurrent games.

## Memory and shared services

Forward packing retains the pattern prefix and filtered samples. ABI 002F
shrinks the last retained object and releases whole tail objects without another
allocation, catalog slot or sample copy. Disk originals remain untouched.

| Local file | Raw bytes | Prepared bytes | Raw banks | Retained banks |
| --- | ---: | ---: | ---: | ---: |
| 1979AA | 3,073 | 2,586 | 1 | 1 |
| STARWAR | 49,477 | 33,468 | 4 | 3 |
| AIRWOLF | 121,555 | 72,067 | 8 | 5 |
| TAKME | 196,625 | 117,794 | 13 | 8 |

AIRWOLF releases 48 KiB and TAKME 80 KiB. This is filtering/packing, not lossless
compression. Native builds select APP_MOD_PREPARE_SHIFT=1 (two-to-one); SDK
source default remains 2 (four-to-one). Rate and preparation are build settings,
not command options. Two-to-one retains valid word-based loop/sample lengths.

The mixer uses 96-output-sample blocks, four 256-byte raw caches and 16 nonzero
volume tables (4,096 bytes); silence needs no table. Direct accumulation removes
a duplicate sum buffer/copy. Short-loop refill reuses complete bytes already
cached, preserving volume-change behavior and avoiding repeated bank reads.

Resource loading and transfers share initialized state and a 128-byte workspace
below $4000. Buffers wholly below the window transfer directly; others bounce
safely. Link those modules before song/LUT data and follow MODPLAY's Z80 data
section options. These nonreentrant placement rules also apply to the legacy
single-object loader. Objects/offsets stay 16-bit; the wider file view combines
four objects for at most 262,140 raw bytes. Shared OS/FAT sequential positions
are now 32-bit; ordinary ROM stateless read contracts are unchanged. Empty EOF
segments do not consume catalog slots. The exact-65,535-byte fixture tests this
with the other three slots occupied by foreign owners.

Final executable sizes: 6502 MODPLAY 20,209 bytes, Z80 17,626. Resident SYSTEM:
6502 31,823 bytes (baseline 31,832), Z80 26,916. Features also cost code: this is
not a claim that the whole app became smaller. The existing 512-byte stack gate
is unchanged. Observed 6502 software-stack use is 279 bytes with 233 reserved
remaining, hardware extra 34; Z80 extra stack use 294 with 432 reserved remaining.
Keep map validation and dynamic stack checks; do not spend that reserve on features.

## Kernel contract and handoff

app_pcm_mix.c owns refill/voice policy; app_pcm_mix_span.h defines a private
14-byte work record: cache pointer at 0, volume-table pointer at 2, output pointer
at 4, phase at 6, step at 8, remaining count at 10, wrap flag at 11, bias at 12
and gain shift at 13. Compile-time checks enforce offsets on both targets. Shift
1..6 selects direct signed scaling; otherwise a null table means mute. Nonzero
bias selects a 128-entry half map with a negative-sample correction; zero bias
selects a complete 256-entry signed map (Z80). The kernel advances phase/output/
count, adds samples modulo 256 and returns at the first cache wrap, even on the
last frame. No OS calls or bank switches occur inside this single-producer span.

The 6502 backend uses ptr1/ptr2/ptr3 and tmp1..4 scratch, preserving the C stack
and register bank. The Z80 backend preserves alternate BC/DE/HL and does not
modify IX/IY. Native shift paths patch one private branch operand in writable
app RAM per span; ROM-only consumers use C. Select exactly one backend: the platform assembly span or
app_pcm_mix_span.c, the portable fallback. Native production rates assume the
measured kernels; a C-only port must measure/select its own sustainable rate.
Decoder/effects, cache/refill, storage and cleanup remain common C. Public OS and
SDK contracts remain C; this adds no CPU-specific game or BASIC API.

## Late underrun and FIFO scheduling

Hardware found TAKME underrunning near 2:23; the old 1024-byte-watermark scheduler
reproduces this at 144.792 seconds in output/modplay-takme-long-before.log.
The original 30-second larger-song acceptance did not cover that passage.
This is why an output-rate claim must remain workload-specific.

The larger reserve alone still failed at 144.983 seconds; see
output/modplay-takme-refill-long.log. The 6502 embedded voice caches were above
$4000, forcing every refill through the shared 128-byte bounce workspace.
Move the initialized song/cache state into BANKDATA below the window; the Z80
already used low RAM. The existing OS object reader can now fill all four
caches directly. A new modplay_song_end map marker enforces this on both CPUs.
No private mapper, OS bypass, extra cache or duplicate copy loop is introduced.
In the 6502 30-second TAKME check, inclusive source-read cycles fall from
111,251,701 to 89,592,079 (about 19.5%) across the same 6,146 read calls;
inclusive mix cycles fall about 13%. Small output-count differences reflect
block scheduling at the wall-clock cutoff. Full PROBE output remains bit-exact.
The corrected 6502 plays all of TAKME to natural completion with no FIFO
empties and a minimum observed reserve of 839 bytes; its long-run log is
output/modplay-direct-cache-long.log. Z80 also completes the entire song with
no FIFO empties and a 922-byte minimum reserve. Both complete regression suites
pass in output/modplay-direct-cache-acceptance.log. The user subsequently
confirmed the complete corrected TAKME song and natural stop on 6502; no
further 6502 hardware rerun is requested for this change. Z80 hardware
acceptance of full TAKME playback/natural completion is now confirmed too
(2026-12-04); unperformed additional hardware cases are not inferred. The diagnostic TAKHOT excerpt (orders 22..24) is generated only in
ignored private test images from the local original, never staged or published.

The revised scheduler starts after at least 3072 bytes are queued. AFLOW means
fewer than 1024 bytes occupied, so at least 3072 bytes can safely be written to
the 4095-byte usable FIFO. Track that conservative credit, split a block at its
boundary and wait for AFLOW only when credit is exhausted. Consumption only
increases available space; no elapsed-time estimate, busy FIFO-full write or new
IRQ wiring is required. Idle/startup credit is capped at 4095 bytes. Every block
retains cancellation, timeout and underrun checks. No extra sample buffer is
allocated. Guest tracing checks occupancy stays below full and records minimum
and peak occupancy. Long checks use the entire local TAKME song, about 264.56
seconds of tracker time, rather than another short start-of-song sample.

Stereo and a bounded live four-voice display are tracked in NEXT_WORK.md. Stereo
doubles output bytes at equal rate, while its mixer cost must be measured;
channel meters should redraw only changed fields at a lower rate with audio
priority. Neither is part of this stability correction.

## Remaining quality limits

Signed 8-bit stereo PCM, nearest-neighbor Q8 resampling, 17 volume levels and
half-sized sample preparation remain audible limits. Supported effects and
validation limits are listed in MODPLAY.md. A 694 KiB source still requires
streamed preparation/loading. Additional effects, interpolation, broader
compatibility, background-game CPU reserve and interactive player/tracker UI remain future
work. Measure each before raising rates or reducing memory/stack guards.
