# MODPLAY PCM hardware acceptance, 2026-12-04

Historical accepted checks, retained for reproduction. This is not the current hardware request. See [the current player guide](../../audio/MODPLAY.md).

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
