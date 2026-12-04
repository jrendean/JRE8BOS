# MOD playback: performance and memory

Baseline: commit 09e05ee, hardware-accepted low-rate proof. Current candidate:
OS ABI 002F, shared C refactoring, native mixer spans on both CPUs and two-to-one
sample preparation. Corrected full-song TAKME playback/natural completion is
hardware-accepted on both CPUs (2026-12-04). Emulator checks alone
are not hardware acceptance. See [deployment/checks](MODPLAY.md) and
[results](MODPLAY_RESULTS.csv).

## Measurements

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
12-byte work record: cache pointer at 0, volume-table pointer at 2, output pointer
at 4, phase at 6, step at 8, remaining count at 10 and wrap flag at 11. Compile-time
checks enforce offsets on both targets. The kernel advances phase/output/count,
adds signed samples modulo 256 and returns at a cache boundary. A null table
mutes addition while still advancing playback. No OS calls or bank switches
occur inside the kernel. This private API is single-producer, not reentrant.

The 6502 backend uses ptr1/ptr2/ptr3 and tmp1..4 scratch, preserving the C stack
and register bank. The Z80 backend preserves alternate BC/DE/HL and does not
modify IX/IY. Select exactly one backend: the platform assembly span or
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

Mono signed 8-bit PCM, nearest-neighbor Q8 resampling, 17 volume levels and
half-sized sample preparation remain audible limits. Supported effects and
validation limits are listed in MODPLAY.md. A 694 KiB source still requires
streamed preparation/loading. Richer effects, stereo/interpolation, broader
compatibility, background-game CPU reserve and player/tracker UI remain future
work. Measure each before raising rates or reducing memory/stack guards.
