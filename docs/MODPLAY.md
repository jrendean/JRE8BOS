# MODPLAY: native sampled music

The accepted stereo baseline is e42898f: 12207 Hz on 6502 and 6104 Hz on Z80,
including the corrected cached launch. This change adds 3/4/EA/EB/EE effects,
a bounded live VERA text panel and a dedicated optimization pass. Its focused
hardware checks passed on both boards by user report (2026-12-04), closing this
bounded batch. Earlier stereo/mono evidence remains scoped to those builds. See [measurements](MODPLAY_PERFORMANCE.md) and the
[optimization review](MODPLAY_OPTIMIZATION.md). This is a standalone player;
background game music and tracker editing remain future work.

## Install and check this change

Copy matching `output/sd/<cpu>/SYSTEM.BIN`, `UTILS/MODPLAY.COM` and the staged
`MODS` folder. Both systems need the updated SYSTEM: 6502 gains a direct bank
read path; both builds share the corrected object EOF check. ABI stays 002F.
No ROM, BASIC, game or ATtiny update is needed. Managed emulator images are
refreshed with staging. Reboot once after copying so the old SYSTEM/cached COM
cannot be reused.

Accepted checks, retained for reproduction; no repeat is requested. The user
confirmed both worked on both systems (2026-12-04). These bare commands run
consecutively, without a reset or another app between them:

```text
MODPLAY MODS/BLADERAV.MOD
MODPLAY MODS/TAKME.MOD
```

1. Let BLADERAV play for about 30 seconds. Music should continue while the VERA
   panel changes order/row, instrument numbers, volumes, effect codes and level
   bars. Press Ctrl-C: audio stops and the prompt returns. These are sampled
   amplitude bars, not peak/RMS meters; they may miss a short sound. There are
   no new keys, pause controls or browser yet. The display scans at most one
   field per observed VSYNC (18 fields, roughly three complete scans/second
   when idle time permits), and leaves unchanged fields alone.
2. Run TAKME immediately afterward and let it finish naturally, about 4 minutes
   25 seconds, without an underrun/read error. This covers the shared read path,
   the previously difficult late passage and cached relaunch. The status line
   remains **12207 Hz stereo on 6502**, **6104 Hz stereo on Z80**.

No repeat PAN, amplifier, BASIC, game or PSG hardware suite is requested. Full
BLADERAV and other corpus playback are checked automatically; physical audible
quality is not inferred from emulator output. Move the single amplifier between
boards as before.

Loading, validation and sample preparation finish before playback starts.
Stereo uses classic MOD hard panning: voices 1/4 left and 2/3 right. Additional
local examples are inventoried in [MOD_ASSESSMENT](MOD_ASSESSMENT.md); BLADERAV
now fits the implemented effect subset. Supplied music stays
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
- Effects **0, 1, 2, 3, 4, 9, A, B, C, D, F**, plus **EA, EB, EE**. Other
  E subcommands and unsupported effects/signatures fail before PCM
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
  owned FIFO, restores its previous stopped control and releases only its objects.
  The text panel clears once before audio and positions the shell cursor on exit;
  it does not change graphics/PSG/IRQ enables. Previous FIFO contents are not restored.
  Observed underrun or a bounded FIFO timeout stops with an error.

## Shared implementation and placement

- `app_mod.c/.h`, `app_mod_fx.c`: shared validation, notes/effects, tracker ticks
  and wide file positions. Finetune factors are prepared once per sample.
- `app_mod_ui.c/.h`: bounded dirty VERA text fields through existing OS services.
- `app_mod_prepare.c`: cancellable, forward-safe filtering/packing; metadata
  points at the packed samples before any original tail objects are released.
- `app_pcm_mix.c/.h`: nonreentrant four-voice mixer, 256-byte raw caches and
  bounded 128-frame blocks (256 stereo bytes). Short loops reuse complete loop bytes already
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
reference. Native/C parity covers 1080 span cases per CPU; a complete portable C
render checks the native player's output hash. See the performance guide for
kernel layout, register rules and measured benefit.

3xx slides toward a target without retriggering the sample and remembers its
speed; 4xy remembers speed/depth nibbles independently and applies sine vibrato
without changing the stored base period. EA/EB adjust volume at tick zero and
clamp to 0..64. EE repeats a row for the requested additional cycles without
retriggering notes, while ongoing effects continue. These bounded semantics are
tested against the documented behavior in the
[ProTracker replayer reference](https://github.com/8bitbubsy/pt2-clone/blob/master/src/pt2_replayer.c);
full Amiga/ProTracker quirk compatibility is not claimed.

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

`-Guest -LargeOnly -LargeSeconds 300 -LargeSong BLADERAV.MOD` checks the complete
roughly 210.31-second new-effects song. `-Guest -CorpusOnly -LargeSeconds 30`
checks all seven additions on each CPU, stopping earlier on natural completion.
Thirty-second previews are not full-song acceptance for the six other additions.

[Results](MODPLAY_RESULTS.csv) distinguish old accepted hardware from the upgrade;
[staged hashes](MODPLAY_MANIFEST.csv) identify deployment artifacts. Detailed
logs stay under ignored output. [The original assessment](MOD_ASSESSMENT.md)
remains historical context, not current implementation status.
