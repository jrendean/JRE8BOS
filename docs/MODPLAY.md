# MODPLAY: native sampled music

The original low-rate proof is hardware-accepted on both boards. The current
quality/memory upgrade passes automatic checks and full TAKME playback through
natural completion on both physical boards (2026-12-04). See
[performance and limits](MODPLAY_PERFORMANCE.md).
This is a standalone player, not background game music or a complete tracker.

The first 6502 quality check passed PROBE/AIRWOLF, but TAKME underran around
2:23 on hardware; the initial emulator profile also failed near 144.8 seconds.
The earlier 30-second checks missed that passage. More FIFO reserve alone
still failed near the same time. The 6502 sample caches now sit below the bank
window so shared OS reads can fill them directly, removing bounce copies/calls.
A placement gate protects that layout. The refill correction also
prefills at least 3072 bytes and tracks guaranteed free-space credits after
AFLOW, rather than keeping only about 1024 bytes queued. It retains the selected
sample rate, exact PCM output and bounded writes. Full-song automatic validation
now passes on both CPUs. The user also confirms complete corrected TAKME
playback and expected natural completion on both physical boards. No additional
hardware check is requested for this change. See the results file for scope.

## Install and check this change

Copy these files from the matching `output/sd/<cpu>` tree:

- Root `SYSTEM.BIN` (OS ABI 002F or later is required).
- `UTILS/MODPLAY.COM`.
- The staged `MODS` folder.

No ROM, ATtiny, BASIC or BRICKRUN update is required. Use the working VERA/LM324
hookup; the one amplifier can be moved between boards as before.

The corrected 6502 build is hardware-accepted: prior PROBE/AIRWOLF checks and
the full TAKME natural-end rerun pass. No further 6502 hardware checks are
requested for this change. The old failure was near 2:23; the corrected song
plays through its roughly 4-minute-25-second duration and stops as expected.

The Z80 full TAKME playback/natural-end check is also accepted. Its additional
PROBE/AIRWOLF hardware runs are not claimed as performed; automated checks cover
those songs and cancellation/cleanup. The agreed full-song regression is closed
on both CPUs. No repeated hardware suite is requested.

Loading, validation and sample preparation finish before playback starts. Mono
is sent to both VERA output channels. STARWAR remains another supported song.
AIRWOLF is a byte-identical staged alias for local `AIRWOLF!.MOD`; the image
builder's filename policy excludes `!`. Originals remain unchanged and ignored
by Git; the supplied music is not included in public source/fixture commits.

## Current contract

- `MODPLAY <file.mod>` loads, validates, prepares and plays. Ctrl-C cancels
  loading/preparation/playback. Normal order-list end or F00 stops; an explicit
  backward B jump may loop. There is no pause UI, browser or tracker editor yet.
- Four-channel, 31-instrument `M.K.` modules up to **262,140 bytes**, subject to
  free catalog slots and app banks. Each sample is at most 65,534 bytes.
  AIRWOLF (121,555) and TAKME (196,625) now fit. A 694 KiB module still needs a
  streaming/preparation design; four segmented objects do not make it fit RAM.
- Effects **0, 1, 2, 9, A, B, C, D, F**. Other effects/signatures fail before PCM
  starts. Instrument/period/volume/loop bounds, all stored patterns, break BCD
  and at most 256 trailer bytes are checked. Periods 28..4095 and finetune
  nibbles 0..15 are accepted. This is not full ProTracker dialect/hardware fidelity.
- Candidate rates at 10 MHz: **6502 about 9,155 Hz (VERA rate 24)**;
  **Z80 about 4,578 Hz (rate 12)**. The format engine and mixer policy are shared.
  Pitch/ticks derive from the selected PCM clock, not CPU loop speed or VSYNC;
  fractional samples/division remainders carry across ticks and tempo changes.
- Signed 8-bit mono, nearest-neighbor resampling, 17 volume levels and PCM
  volume 12/15 remain quality limits. Two-to-one box averaging still limits
  instrument bandwidth; raising the output rate does not restore discarded
  source detail. These are measured workloads, not arbitrary-MOD guarantees.
- Preparation filters and packs samples in the private RAM copy, updates their
  source offsets/loop metadata and truncates/releases unused tail banks. Pattern
  bytes remain intact; disk files are never rewritten. Two-to-one preparation
  preserves the original word-based sample and loop lengths exactly.
- Playback refuses an already-running PCM session. Cleanup stops/resets the
  owned FIFO, restores its previous stopped control, releases only its objects
  and leaves PSG/video/IRQ enables alone. Previous FIFO contents are not restored.
  Observed underrun or a bounded FIFO timeout stops with an error.

## Shared implementation and placement

- `app_mod.c/.h`: validation, notes/effects, tracker ticks and wide file positions.
- `app_mod_prepare.c`: cancellable, forward-safe filtering/packing; metadata
  points at the packed samples before any original tail objects are released.
- `app_pcm_mix.c/.h`: nonreentrant four-voice mixer, 256-byte raw caches and
  bounded 96-output-sample blocks. Short loops reuse complete loop bytes already
  in the cache; no overlapping memcpy or repeated bank fetch is needed. Fully
  consumed one-shot voices become inactive. Volume changes still use raw caches.
- `app_pcm.c/.h`, `app_platform_vera_pcm.c`: FIFO ownership/status and thin bus
  transports. The 6502 DATA writer remains a direct unindexed MMIO store.
- `app_resource.c`, `app_resource_file.c`, `app_resource_position.c`: one stream
  loader, a bounded wider file view over existing 16-bit objects, checked segment
  splitting and physical tail-bank trimming. No new mapper or private FAT implementation.
  The optional legacy single-object adapter/status strings are in
  `app_resource_single.c`; MODPLAY does not link that unused adapter.
- `app_resource_transfer.c`: strict copies through the OS. Buffers wholly below
  $4000 go directly through the ABI; other buffers use the fixed 128-byte safe
  workspace. Loaders and workspace are nonreentrant, initialized and placed below
  the bank window. Link these resource modules before the large song/LUT data.
  Runtime/map checks protect placement; partial transfer failure is reported.

OS ABI 002F keeps file handle/count argument layouts unchanged, while private
handle and cursor positions become 32-bit. Sequential reads now reach actual
EOF above 64 KiB. Catalog objects and their offsets remain 16-bit. The ROM's
stateless 16-bit reader is unchanged. C and both BDOS version replies are checked
for consistency by the memory validator; MODPLAY rejects an older system.

Z80 uses SO2 for the measured mixer; SO3 has crashed on an earlier variant.
Initialized strings and compiler `code_l` helpers must precede BSS to enter the
COM. New long-value initialization exposed a missing helper section; the linker
metadata and placement gate now cover it. Both CPUs use private native span
kernels behind the C API. The portable C span remains a fallback and test
reference. Native/C parity covers 720 span cases per CPU; a complete portable C
render checks the native player's output hash. See the performance guide for
kernel layout, register rules and measured benefit.

VERA PCM register behavior follows the
[VERA programmer reference](https://github.com/X16Community/x16-docs/blob/master/X16%20Reference%20-%2009%20-%20VERA%20Programmer%27s%20Reference.md).

## Reproduce

```text
make system_6502 system_z80 app_6502_MODPLAY app_z80_MODPLAY
scripts/test_mod.ps1 -Guest
scripts/test_fat.ps1
scripts/validate_memory.ps1 -Platform all -AppComs MODPLAY.COM
```

`-Guest -ProbeOnly` runs the short natural/cancel profile on each selected CPU;
`-Guest -LargeOnly` runs the two locally supplied larger songs for 30 simulated
seconds each. Use `-LargeSeconds 300 -LargeSong TAKME.MOD` to cover the entire
song and the reported late underrun; the run ends early at a normal song end.
Full mode includes the generated 30.72-second four-voice STRESS
fixture, full small songs, invalid/oversized inputs, load/preparation/playback
cancellation, bank cleanup, exact-65,535-byte loading with three foreign catalog
slots occupied, and a stopped-FIFO-clock failure. LargeOnly requires
the local files; generated probes and portable tests require no copyrighted music.
Tests reuse the existing emulator core without device changes. The FAT cursor
fixture independently checks a generated 70,003-byte stream, actual EOF and a
backward read crossing 64 KiB on both production compilers.

[Results](MODPLAY_RESULTS.csv) distinguish old accepted hardware from the upgrade;
[staged hashes](MODPLAY_MANIFEST.csv) identify deployment artifacts. Detailed
logs stay under ignored output. [The original assessment](MOD_ASSESSMENT.md)
remains historical context, not current implementation status.
