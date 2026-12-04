# MODPLAY: native sampled music

The mono baseline is committed as 64dacd6 and hardware-accepted on both boards,
including full TAKME playback/natural completion. The stereo/rate update passes
both-CPU full-song emulator checks and is hardware-accepted on both systems
(2026-12-04). See [measurements and limits](MODPLAY_PERFORMANCE.md). This is a
standalone player, not background game music or a complete tracker.

The Z80 hardware check accepted PAN but found that a following bare MODPLAY
command failed with "read failed" before audio started. The shell reuses the
loaded COM; FIFO credit had retained its previous initialized-DATA value.
The corrected build puts that counter in BSS and safely acquires the first
credit before playback. Exact bare PAN/TAKME/PAN sequences now pass on both
emulated CPUs, including warm cancellation and another successful launch;
reference PCM hashes and memory guards still pass. This corrects launch state,
not disk contents or playback rate. The user confirms the Z80 warm-launch fix
works, then confirms 6502 stereo works too (2026-12-04). The bounded stereo
hardware batch is closed; no additional hardware tests are requested for this
change. Individual track details beyond the user reports are not inferred.

## Install and check this change

For an installation already running the accepted mono upgrade, copy only the
matching output/sd/<cpu>/UTILS/MODPLAY.COM and MODS/PAN.MOD. SYSTEM ABI 002F,
ROM, BASIC, game and ATtiny files are unchanged by this stereo pass. A fresh
installation also needs the matching SYSTEM.BIN and staged MODS folder.
Both managed emulator images are refreshed when staging changes. If replacing
an already-loaded COM, reboot once after copying it so the old cached image is
not reused. For this launch-state correction only MODPLAY.COM changes; PAN.MOD
from the previous stereo test is unchanged.

Accepted hardware check, retained for reproduction; no repeat is requested.
Run these two bare commands consecutively on each board, without a reset or
another application between them:

```text
MODPLAY MODS/PAN.MOD
MODPLAY MODS/TAKME.MOD
```

PAN plays four separated notes in about four seconds: **left, right, right,
left**, then stops. Listen with both amplifier/speaker channels connected;
a missing side or swapped speakers would obscure the result. This tests the
new panning/output path, not another amplifier construction task.

Let TAKME reach its natural end, about 4 minutes 25 seconds, with recognizable
music, stereo separation, no underrun and a clean prompt. The status line should
report **12207 Hz stereo on 6502**, **6104 Hz stereo on Z80**. No old mono,
PROBE/AIRWOLF, BASIC, game or PSG hardware suite is requested. Ctrl-C remains
available if needed; cancellation/error/cleanup paths are covered automatically.
The user can move the one amplifier between boards as before.

Loading, validation and sample preparation finish before playback starts.
Stereo uses classic MOD hard panning: voices 1/4 left and 2/3 right. Additional
local examples are inventoried in [MOD_ASSESSMENT](MOD_ASSESSMENT.md); six new
files fit the current effect set, while BLADERAV uses unsupported 3/4/E effects.
Their playback is not inferred from layout inspection. Supplied music stays
local and ignored by Git.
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
- Candidate rates at 10 MHz: **6502 about 12,207 Hz (VERA rate 32)**;
  **Z80 about 6,104 Hz (rate 16)**. The format engine and mixer policy are shared.
  Pitch/ticks derive from the selected PCM clock, not CPU loop speed or VSYNC;
  fractional samples/division remainders carry across ticks and tempo changes.
- Signed 8-bit stereo, nearest-neighbor resampling, 17 volume levels and PCM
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
  bounded 96-frame blocks (192 stereo bytes). Short loops reuse complete loop bytes already
  in the cache; no overlapping memcpy or repeated bank fetch is needed. Fully
  consumed one-shot voices become inactive. Volume changes still use raw caches.
- `app_pcm.c/.h`: shared FIFO ownership/status; APP_PCM_CHANNELS selects the
  producer format at build time (SDK default mono, native MODPLAY stereo).
- `app_pcm_planar.c`: portable planar-to-interleaved writer reference. Native
  pcm_planar_6502.s / pcm_planar_z80.asm writers use the same C signature and
  reserve-space contract. The 6502 stores remain unindexed MMIO; Z80 uses the
  existing low-byte-decoded PCM port. No mapper/FAT/audio policy lives here.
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

`-Guest -WarmOnly` checks real cached bare PAN/TAKME/PAN launches, without BANK
or another transient between them; TAKME runs for ten simulated seconds then
Ctrl-C verifies a subsequent launch. `-Guest -ProbeOnly` runs the short natural/cancel profile on each selected CPU;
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
