# MODPLAY: native sampled music

2026-12-05 [resource EOF recovery](../completed/audit/RESOURCE_EOF_RECOVERY.md) fixes loading when
only the payload's banks remain free. Both-CPU constrained-bank playback/hash,
Ctrl-C and cleanup checks pass in the existing emulator. Only MODPLAY.COM needs
updating for this follow-up; rates, ROM, SYSTEM, ATtiny and the earlier scoped
physical audio acceptance below remain unchanged. No mandatory hardware repeat.

The accepted PCM scrub raises stereo playback to **19836 Hz on 6502**
and **9155 Hz on Z80** (VERA rates 52/24), from the hardware-accepted
12207/6104-Hz `73612e0` baseline. Both-CPU automated validation is recorded in
[results](MODPLAY_RESULTS.csv); the user confirms the scoped hardware checks below pass on both systems (2026-12-04).
See the dedicated [PCM performance/memory review](../completed/audio/PCM_PERFORMANCE.md) for
coverage, exact footprint tradeoffs and rejected experiments. Earlier effects,
live-display and stereo hardware acceptance remains scoped to those builds.
Background game music and tracker editing remain future work.

## Install and reproduce the accepted checks

Copy matching `output/sd/<cpu>/SYSTEM.BIN` and `UTILS/MODPLAY.COM`. The existing
MODS files are unchanged. Both SYSTEM files change; ABI stays 002F. No ROM,
BASIC, game or ATtiny update is needed. Managed emulator images match staging.
Reboot once so the old SYSTEM/cached COM cannot be reused.

These checks passed on both systems by user report (2026-12-04), closing this
physical batch. No repeat is requested. Retained for reproduction, with the single amplifier moved
between boards as needed. No cumulative BASIC/game/PSG suite is requested.

On **Z80 only**, first run `MODPLAY MODS/PAN.MOD`. Listen for left, right, right,
left over about four seconds, then a clean stop. Its interleaving writer changed;
the 6502 writer did not.

Then on **both CPUs**, run these bare commands consecutively, without resetting
or running another app between them:

```text
MODPLAY MODS/BLADERAV.MOD
MODPLAY MODS/TAKME.MOD
```

1. Let BLADERAV play about 30 seconds with the live panel changing. Listen for
   clean continuous stereo, then Ctrl-C to stop and return to the prompt.
2. Run TAKME immediately and let it finish naturally, about 4 minutes 25 seconds.
   There should be no underrun/read error or stuck audio. Confirm the status
   line says **19836 Hz stereo on 6502**, **9155 Hz stereo on Z80**.

That is two checks on 6502 and three on Z80. Full BLADERAV and additional-file
previews are automated; emulator success does not establish audible quality.

The panel still scans at most one changed field/four characters per observed
VSYNC when FIFO time permits. Its 18 fields show queued order/row, instrument,
volume, effects and sampled-amplitude bars, not sample-accurate playback or
peak/RMS levels. No new keys or pause controls are introduced.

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
- Candidate rates at 10 MHz: **6502 about 19,836 Hz (VERA rate 52)**;
  **Z80 about 9,155 Hz (rate 24)**. The format engine and mixer policy are shared.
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
  bounded 192-frame blocks (384 stereo bytes). Short loops reuse complete loop bytes already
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
reference. Native/C parity covers 3456 span cases per CPU; a complete portable C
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
logs stay under ignored output. [The original assessment](../completed/audio/MOD_ASSESSMENT.md)
remains historical context, not current implementation status.
