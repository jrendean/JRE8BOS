# MODPLAY interactive controls

2026-12-06. Automatic evidence and staged artifact hashes are recorded below.
The user reports the scoped pause/resume, volume, restart, cached-default and
stop checks pass on both physical boards (6502 and Z80), 2026-12-06.
This batch is complete; the procedure below is retained for reproduction.

## Behavior and implementation

| Key | Action |
| --- | --- |
| SPACE or P | Pause/resume, preserving the FIFO, tracker position and sample phases. |
| R | Restart at the beginning using the already prepared RAM samples. Keeps volume; stays paused if paused. |
| + / - | Master volume 0..15, clamped, default 12 on every launch. Zero mutes while playback continues. |
| Q / Ctrl-C | Stop and return to the shell, including while paused. Ctrl-C also cancels loading/preparation. |

The panel shows PLAY/PAUS and VOL. Order/row and levels describe queued audio,
so they can lead the sound by a FIFO's worth. Control status updates use the same
one-field/four-character dirty renderer; no screen clear on a key press. Input
is bounded to one OS event per two observed VSYNCs, deferred while the FIFO is
low (except when paused). Only keyboard character
events act; make/break and other devices are ignored. This is a command player,
not an input-event monitor. PCM timing remains independent of VSYNC.

Pause sets only PCM rate to zero and suspends tracker/mixing/timeout work.
Resume consumes the preserved FIFO before continuing the same sample stream.
Restart resets the FIFO and shared engine's mutable state; sample metadata,
source ownership and filtered data persist. No second load or destructive
second preparation occurs. Shared `app_pcm_volume` changes format/volume without
the FIFO reset bit; gain maps and per-instrument volumes are unchanged.
The VERA PCM rate/control and resource ownership are restored on every exit;
PSG and interrupt enables remain untouched.

The engine groups mutable fields so open/restart share one initializer.
Validation and row decoding share a 16-byte scratch buffer: these entry points
are nonreentrant, as is the mixer. C APIs and native mixer kernels are retained;
no OS ABI or loader size/stack limits are relaxed.

## Scoped hardware check

Update only `UTILS/MODPLAY.COM` from the matching `output/sd/<cpu>` and reboot
once. On each board, using the one amplifier as convenient:

If `MODS` is missing after a clean build, run
`scripts/stage_mod_samples.ps1 -Machine all -IncludeLocal` on the development
PC, then copy the restored `output/sd/<cpu>/MODS` folder to the card too.
The script retains the supplied originals and refreshes the emulator images.

```text
MODPLAY MODS/TAKME.MOD
```

1. Let music start. Press SPACE: audio stops and PAUS appears. Wait a moment;
   press SPACE again: it continues from the same place.
2. Hold/tap `-` until VOL 00: music mutes. Use `+` to restore an audible volume;
   the display stops increasing at 15. Playback should stay smooth while adjusting.
3. Press P to pause, R to rewind, then P to resume. The song starts again from
   its beginning (its opening is quiet), without another loading/preparing phase.
4. Press Q. Run the same command again: VOL starts at 12. Pause, then Ctrl-C;
   it returns to the prompt with no stuck audio.

No whole-song replay, PSG/BASIC/game suite or ROM flash is requested.

## Automatic reproduction

```powershell
make app_6502_MODPLAY app_z80_MODPLAY
scripts/validate_memory.ps1 -Platform all -AppComs MODPLAY.COM
scripts/test_mod.ps1 -Guest -ControlsOnly
```

The focused mode runs only PCM ownership/volume, dirty UI and prepared-engine
restart fixtures on both compilers, then the existing native guest emulator.
It checks frozen paused FIFO and produced bytes, volume bounds without resets,
paused restart against a fresh 4096-byte prefix, the full independent PROBE PCM
hash at each native rate, natural completion, cached launch defaults and paused
Q/Ctrl-C cleanup. Large-corpus and unchanged BASIC suites are excluded.

## Results and artifact identity

All focused compiler fixtures and native control checks pass on both CPUs.
The prepared restart's full PROBE render retains the independent hashes
`843416E5` (6502) and `9CA6C8B9` (Z80), including active serial/adapter key
bursts and ignored raw/mouse events.
The complete TAKHOT diagnostic excerpt (about 23 seconds) also finishes without
FIFO empties: observed minimum occupancy 516 bytes on 6502, 614 on Z80.
This is bounded timing evidence, not a full-corpus or audible-quality claim.
The legacy profile's poll counter watches the abort-only helper; active control
polling is covered by adapter-burst checks, not measured as zero cost.

| CPU | COM bytes | BSS bytes | Placement |
| --- | ---: | ---: | --- |
| 6502 | 18,920 | 510 | 1,562 bytes before the app stack/guard; measured software stack 269/512 bytes in TAKHOT. |
| Z80 | 19,200 | 512 | Initialized image reaches the existing $7800 boundary; BSS ends at $7A00 exclusive. Measured stack remains 443 bytes above $8000. |

Z80 strings precede the page-aligned gain maps in a generated layout derived
from the shared template. Its fixed BSS origin, native cache/LUT alignment and
loader limits are unchanged. There is little spare image space on Z80; further
features need measured recovery or a separate overlay design.
See [the staged SHA256 manifest](MODPLAY_CONTROLS_ARTIFACTS.csv). Both managed
emulator SD images were refreshed. Logs remain in `output/logs`:
`mod-controls-validation.log`, `mod-controls-6502-final.log`, `mod-controls-z80-final.log`,
`mod-controls-hot-guest.log`, `mod-controls-memory.log` and
`mod-controls-staging.log`. The focused control case is repeated only after its
fixture is extended; unchanged full language/song corpora are not rerun.
