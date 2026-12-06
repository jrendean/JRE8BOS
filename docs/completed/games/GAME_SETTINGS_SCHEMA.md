# Game-defined settings delivery

2026-12-06. Both production compilers and native guest checks pass. The user
confirms the scoped settings checks work on both physical systems after the
legacy OS/GAMECFG.COM shadow was removed. This batch is complete; the procedure
below is retained for reproduction, not a request to repeat accepted checks.
This replaces the deferred schema work in the
[accepted version-1 guide](GAME_SETTINGS_V1.md), without
reopening its earlier game/audio checks. The [current contract and authoring
instructions](../../games/GAME_SETTINGS.md) own format/API details.

## Delivered boundary

- One JSON definition generates a game's numeric C profile and discovery GSC.
  GAMECFG links no game implementation or per-game option table. BRICKRUN's
  four shared controls and SFXDEMO's PASSES/EFFECT demonstrate distinct schemas.
- Up to 12 stable-ID unsigned 16-bit, boolean or choice options. Metadata exposes
  current/inherited/default values, bounds, units, descriptions and choices.
  Common inheritance applies only to supported shared IDs; reset clears one layer.
- Version-1 files load without a write. The next edit writes explicit version-2
  ID/value records. Unknown/removed IDs are ignored, profile order is irrelevant,
  and invalid known values reject the whole layer. Unsupported format versions
  fail closed. Multiple CLI pairs validate before one save.
- GAMECFG.COM is a small fixed frontend. GAMECFG.OVL returns before the existing
  FWRITE overlays it; the fixed path/packet/callback survive the write. Exact
  layout, kind/CPU/CRC and both memory gates apply. FWRITE bytes are unchanged.
- BRICKRUN's byte facade shares the wire codec and file reader, while omitting
  general profile merging from this constrained consumer. It no longer links
  the unused raw-SNES extraction unit; normal stateful SNES handling is retained.
  New consumers use the generic 16-bit loader. SDK/source comments document the
  intentional boundary and startup-only scratch. No new assembly/OS ABI/bank
  reservation or settings I/O in frame loops is introduced.

## Automatic validation

```powershell
make app_6502_GAMECFG app_z80_GAMECFG app_6502_BRICKRUN app_z80_BRICKRUN app_6502_SFXDEMO app_z80_SFXDEMO
scripts/test_game_settings.ps1 -Guest
scripts/validate_memory.ps1 -Platform all -AppComs "GAMECFG.COM BRICKRUN.COM SFXDEMO.COM"
```

When only app code changed and accepted SYSTEM outputs already exist, the build
can use `make -o system_6502 -o system_z80` with the same targets to avoid
rebuilding the unchanged kernels. Build scripts use the existing compiler,
overlay builder and checked shared writer recipe; normal staging includes GSCs
and GAMECFG.OVL. Individually built apps are staged together using
`scripts/stage_game_settings.ps1 -Machine all`.

Focused compiler fixtures cover full 12-option limits, 65535-valued fields,
profile reordering, unknown/reserved/duplicate IDs, malformed metadata/packets,
version-1 compatibility, layer atomicity, common filtering, defaults/reset,
read failures and closure, plus the compact byte facade. Native tests cover
both installed profiles, named choices, metadata display, legacy migration,
consecutive bare GAMECFG launches, persistence, invalid multi-pair edits,
missing engine/writer recovery, game inheritance and exact keyboard/SNES speeds.
SFXDEMO runs only the saved single PING pass, proving its custom values reach
actual consumer logic. Old BASIC, MOD corpora and full game releases are excluded.

All pass on both CPUs. Logs: `output/logs/settings-validation.log`,
`settings-build-6502.log`, `settings-build-z80.log`,
`settings-games-final-build.log`, `settings-memory.log`, `settings-staging.log`,
`settings-compatibility-final.log` and `settings-index-build.log`.
The staged hashes are in [the manifest](GAME_SETTINGS_SCHEMA_MANIFEST.csv).
Hardware feedback exposed an old staged OS/GAMECFG.COM shadowing the new
UTILS copy. The old smoke setup masked this by overwriting the OS copy. It now
installs in UTILS and preserves the actual search path; the shared staging helper
removes obsolete root/OS aliases. The corrected native install checks are logged
in `output/logs/settings-lookup-final.log`.

Both managed emulator images match the staged SD folders, including MODS.

## Current footprint

| CPU | Artifact | File bytes | BSS bytes | Resident boundary |
| --- | --- | ---: | ---: | --- |
| 6502 | GAMECFG.COM | 2247 | 200 | Ends $368F exclusive, below $4000. |
| Z80 | GAMECFG.COM | 1546 | 200 | Ends $33D2 exclusive, below $4000. |
| 6502 | GAMECFG.OVL | 7543 | 1795 | Includes 20-byte header; module ends $6666, below $7D00. |
| Z80 | GAMECFG.OVL | 5710 | 1795 | Includes 20-byte header; module ends $5F3D, below $7D00. |
| 6502 | BRICKRUN.COM | 20127 | 317 | Ends $7CDC exclusive; 548 bytes before stack/guard, minimum 512. |
| Z80 | BRICKRUN.COM | 18320 | 319 | Ends $793F exclusive; fixed BSS begins $7800. |
| 6502 | SFXDEMO.COM | 5031 | 107 | Ends $4112 exclusive. |
| Z80 | SFXDEMO.COM | 3687 | 107 | Ends $786B exclusive; fixed BSS begins $7800. |

The fixed 128-byte metadata records trade a few cold SD sectors for bounded,
simple parsing; current sidecars are 529/529/273 bytes for COMMON/BRICKRUN/SFXDEMO.
Game descriptors are only eight bytes per option on the two current compilers;
metadata text is absent from game images. BRICKRUN has little growth room on
6502. Further expansion needs measured recovery, not a smaller stack gate.
Register-variable/static-packet experiments were rejected on linked footprint;
no per-CPU compiler-flag change was retained. These are current costs, not a
claim of faster gameplay or a newly measured whole-game performance baseline.

## Scoped hardware cases

Copy the matching staged SD files and reboot once. Changed files are
`UTILS/GAMECFG.COM`, `OS/GAMECFG.OVL`, `GAMES/BRICKRUN.COM`, `GAMES/SFXDEMO.COM`
and the three `GAMES/*.GSC` sidecars. Preserve existing CFG files; they are read
compatibly. Keep the existing `OS/FWRITE.OVL`; ROM/SYSTEM/ATtiny/BASIC are unchanged.

For existing cards, remove obsolete OS/GAMECFG.COM (`DEL OS/GAMECFG.COM`)
once; a file-copy update cannot remove it automatically. Root-level copies can
shadow UTILS too. Qualified `UTILS/GAMECFG ...` bypasses those copies/cache.

On each board, just two cases. Run each command after the preceding app returns
to the prompt; BRICKRUN needs Ctrl-C before its reset command.

1. Shared controls still reach the real game:

```text
GAMECFG BRICKRUN MOUSE 2
GAMES/BRICKRUN
```

Confirm `MOUSE 2/4` in the footer, then Ctrl-C to quit. Run
`GAMECFG BRICKRUN RESET` to restore inherited controls (not necessarily code
defaults if COMMON has saved overrides).

2. A different schema controls a different native app:

```text
GAMECFG SFXDEMO PASSES 1 EFFECT PING
GAMES/SFXDEMO
GAMECFG SFXDEMO RESET
```

SFXDEMO should print `PASSES=1 EFFECT=3`, show only one `Left then right ping`,
and finish by itself. RESET should list PASSES=4 and EFFECT=0/ALL. The terminal
output establishes this settings change; another audio amplifier validation,
full game playthrough, BASIC suite or invalid-file exercise is not requested.
