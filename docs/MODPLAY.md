# MOD playback feasibility and minimal player

Status: native proof player implemented for both 10 MHz CPUs. Real ROM/OS/COM
guest tests pass four-voice PCM playback, including a 7.2-second sustained probe
with no observed FIFO empties. The two small supplied MODs also complete full-song playback in the
emulator without observed empties. **The user confirms both boards play and stop correctly.**
This establishes a limited, low-fidelity software path; it does not establish
full MOD compatibility, high-quality audio, background game music or large-file
streaming. Do not cross MOD playback off as impossible on this hardware.

## Hardware check: two short runs per board

Copy `output/sd/<cpu>/UTILS/MODPLAY.COM` and the matching staged `MODS` folder
to that board's SD card. No ROM, SYSTEM.BIN, BASIC or ATtiny update is needed.
Use the existing working VERA/LM324 audio hookup.

```text
MODPLAY MODS/PROBE.MOD
MODPLAY MODS/STARWAR.MOD
```

PROBE is an original four-voice chord. It plays for about 7.2 seconds and
returns to the shell silently. STARWAR is from the user's local corpus: listen
for recognizable music, then press Ctrl-C. Confirm silence and a usable prompt;
rerun the same command if checking recovery. `MODS/1979AA.MOD` is another small
test option. Loading and sample preparation happen before the playing message;
allow them to finish. Output is mono, sent to both VERA audio channels.

Only this listening/exit check is requested. Old BASIC, BRICKRUN, amplifier and
PSG checks do not need repeating. The original supplied music is ignored by Git;
staged copies and emulator images are local testing artifacts, not licensed
redistribution. Do not add the original MODs to commits or public releases.

## Deliberate first-player limits

- Command: `MODPLAY <file.mod>`. It loads, validates, prepares samples and plays.
  No pause UI, file browser, graphics, tracker editor or saved settings yet.
- Four-channel, 31-instrument `M.K.` layout; raw file size below 64 KiB, using
  the existing bank-object loader. 1979AA and STARWAR fit. AIRWOLF, TAKME and a
  694 KiB example require a larger loader/streaming design and are not supported
  by this executable, even if downsampling would reduce their sample memory.
- Effects 0, 1, 2, 9, A, B, C, D and F; other effects/signatures are rejected
  before starting PCM. Instrument/period/volume/loop bounds and pattern-break
  BCD are validated. Periods 28..4095 and finetune nibbles 0..15 are accepted.
  Mod dialect quirks and Amiga hardware behavior are not fully emulated.
- The order-list end or F00 stops playback. Explicit backward B jumps may loop;
  Ctrl-C exits. Pitch and tracker timing follow the selected PCM sample rate,
  independent of CPU loop speed or VSYNC. VSYNC is used only to bound input
  polling work. Fractional tick samples and division remainders are retained.
- 6502 output: approximately **3,052 Hz**; Z80: **2,289 Hz**, signed 8-bit mono.
  The same C decoder/mixer runs on both. Nearest-neighbor resampling and 17
  volume levels are intentional proof limits. These rates sound muffled and
  may alias; audible quality must be judged on the actual hookup.
- Before playback, four-byte groups of instrument samples are box-averaged in
  the **private banked RAM copy**. Pitch and sample-offset commands compensate
  for this four-to-one reduction. Disk files stay unchanged. Sample ends/loops
  round to this granularity; very short loops can become one-shot samples.
- PCM volume defaults to 12/15. A running PCM session is refused. Cleanup stops
  and resets the owned FIFO, restores its prior stopped control configuration,
  releases the player's banks and leaves PSG/video/IRQ enables alone. Prior
  FIFO contents cannot be restored. An observed underrun stops with an error.

## Why a buffer alone was insufficient

VERA consumes a final PCM stream; it does not decode a MOD or mix four sample
voices itself. Its FIFO buffers temporary work, but sustained CPU production
must keep up. The [VERA reference](https://github.com/X16Community/x16-docs/blob/master/X16%20Reference%20-%2009%20-%20VERA%20Programmer%27s%20Reference.md)
defines the signed formats, FIFO flags and rate formula. Register offsets are
mapped through this project's VERA backend, not X16 host addresses.

The straightforward C mixer was too expensive. Cached Q8 phases, block mixing,
lookup volumes and unchanged-pitch/timing reuse reduce repeated work. Long
native tests then exposed bank-copy bandwidth that short buffered tests hid.
Preparing reduced sample copies before playback reduces that bandwidth. Z80
still needs a lower output rate; equal MHz does not imply equal C throughput.
The format engine is shared, and no new CPU assembly instructions were added.

This is a standalone player budget. A game or tracker UI needs its own measured
CPU reserve. Higher quality, larger files and more effects require further
measurement, not merely a larger FIFO. Hardware clock changes also require bus
timing review. The initial [corpus assessment](MOD_ASSESSMENT.md) remains useful
for planning the larger loader/mixer.

## Source and reproduction

```text
make app_6502_MODPLAY app_z80_MODPLAY
scripts/test_mod.ps1 -Guest
scripts/validate_memory.ps1 -Platform all -AppComs MODPLAY.COM
```

- `src/apps/modplay.c`: minimal command, ownership, pacing, cancellation/exit.
- `app_mod.c/.h`: bounded loader validation and tracker row/tick interpretation.
- `app_mod_prepare.c`: cancellable private-RAM sample preparation.
- `app_pcm_mix.c/.h`: reusable, nonreentrant four-voice block mixer.
- `app_pcm.c/.h`, `app_platform_vera_pcm.c`: PCM ownership/FIFO policy and thin
  CPU transports. The 6502 FIFO writer uses a direct, unindexed MMIO store.
- `app_resource_transfer.c`: shared chunked reads/writes through OS bank APIs,
  using one fixed 128-byte workspace below the mapped window. Placement is
  checked at runtime and in the memory gate. No private mapper/FAT stack.
- `tests/mod`: independent sample/timing/validation assertions, PCM ownership
  tests, original generated probe and native guest timing/cleanup checks.

Z80's SO3 peephole pass crashes on the measured mixer variant; MODPLAY uses
SO2, with matching fixture builds. Its initialized native workspace is linked
first in `code_crt_common`; the shared layout also declares its associated
`rocode_crt_common` strings before BSS so all initialized bytes enter the COM.
This is linker placement metadata; the native startup instructions are unchanged.

Native guest tests reuse the existing emulator core without device changes.
They inspect actual FIFO writes/consumption, sample counts/hashes, instruction-
boundary stack use, cancellation during loading/preparation/playback, invalid
and oversized inputs, bank release, PCM/PSG restoration and repeat launch.
Final native probe: 21,972 bytes / hash 5F4BEB25 on 6502; 16,479 bytes /
hash FD181D6B on Z80, with zero observed empty-FIFO samples during production.
The full 1979AA and STARWAR songs finish on each CPU without underrun reports.
Observed native stack use: 6502 soft stack 310 bytes (202 bytes of its reserved
512 remain), Z80 an additional 307 bytes with 419 bytes above the test floor.
These are sampled workloads, not a worst-case stack or arbitrary-song guarantee.

Local corpus tests run when both supplied small files are present. No corpus
availability is needed for the generated probe or portable fixtures.

Results and exact staged hashes are recorded in [MODPLAY_RESULTS.csv](MODPLAY_RESULTS.csv)
and [MODPLAY_MANIFEST.csv](MODPLAY_MANIFEST.csv); detailed logs stay under ignored `output/modplay-*`.
The local music files retain their original hashes. Unsupported-format
rejection is distinct from a claim that VERA cannot play sampled music.

## Accepted proof and remaining scope

Physical playback and stopping are accepted on both boards. The final automatic
run (`output/modplay-timeout-final.log`) also injects a stopped PCM clock and
verifies bounded FIFO-wait failure and cleanup. This error-only addition needs
no repeated listening. Later physical PASS rows supersede historical pending
rows in the results ledger and identify the exact hardware-tested binaries.

[Shared settings](GAME_SETTINGS.md) and [bounded game hardening](BRICKRUN.md)
are implemented. Higher quality, larger-file loading, broader effect support
and a fancier MOD player/tracker remain separate measured projects.
