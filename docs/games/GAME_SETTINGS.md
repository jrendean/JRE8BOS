# Shared game settings and GAMECFG

Game-defined schemas, unsigned integer/boolean/choice settings and stable-ID
saves are implemented for both CPUs. Automatic checks are recorded in the
[completed delivery batch](../completed/games/GAME_SETTINGS_SCHEMA.md). The user
confirms the scoped hardware checks pass on both systems, 2026-12-06. The [version-1 controls milestone](../completed/games/GAME_SETTINGS_V1.md)
remains accepted. No settings are read or written in the gameplay loop.

## Installing and upgrading

`scripts/build/stage_game_settings.ps1 -Machine all` stages the matching utility,
engine, two consumers and schemas, then refreshes managed emulator images.
Normal app builds use the same helper. It preserves CFG/MOD files and removes
obsolete GAMECFG.COM copies from the staged root and OS directory.

The shell searches the current directory, then OS, then UTILS. On an existing
physical card, an old `OS/GAMECFG.COM` can shadow the new utility even after
copying updated UTILS files. Delete that obsolete OS copy once with
`DEL OS/GAMECFG.COM`; remove a root-level GAMECFG.COM too if one was installed.
Deleting a file from staging does not delete it on a card updated by file copy.
A qualified `UTILS/GAMECFG ...` bypasses both aliases and the cached bare name,
so it is also a quick way to use the new binary without a reboot.

## Using GAMECFG

```text
GAMECFG BRICKRUN
GAMECFG BRICKRUN MOUSE 2 KEYS 7
GAMECFG SFXDEMO
GAMECFG SFXDEMO PASSES 1 EFFECT PING
GAMECFG SFXDEMO RESET
```

`GAMECFG <game|COMMON>` lists every supported option, effective value, code
default, inherited value, whether this layer overrides it, bounds, units and
description. Choice fields also list numeric values and labels. `HELP` after the
ID prints the same listing. Names and choice labels are case-insensitive.
Updates accept decimal or `$`-prefixed hexadecimal values through the existing
OS number parser; choice labels are also accepted. Multiple pairs make one
save, with all pairs validated first. Unknown names, invalid choices and range
errors prevent the entire save. Up to seven pairs fit the argument limit, within the shell command length.

Only IDs with an installed `A:/GAMES/<ID>.GSC` sidecar can be configured; there
is no hard-coded game table in GAMECFG and no executable probing. `COMMON`
selects `A:/GAMES/J8GAME.GSC` and `J8GAME.CFG`. Game IDs are 1..8 ASCII
letters/digits/underscore/hyphen, normalized to uppercase; J8GAME and the COMMON command alias are reserved.
Paths are absolute and independent of the current directory. CFG files are
binary, not INI text: edit the JSON schema when developing a game and use
GAMECFG for saved values, rather than editing CFG/GSC files in VI.

`RESET` writes an empty override set for the target layer. A game's reset
restores inherited common values or its code defaults; COMMON reset restores
code defaults for shared fields. Other existing overrides are retained on an
ordinary update. Missing, unreadable, malformed or invalid-value layers are
ignored atomically, leaving the preceding valid values. Save errors are
reported and current state is reread through the same reader afterward.

## Shipped definitions

| Consumer | Options and defaults |
| --- | --- |
| COMMON / BRICKRUN | MOUSE 1..4, default 1; KEYS/SNES 1..12, default 5; INVERTY 0..1, default 1. |
| SFXDEMO | PASSES 1..8, default 4; EFFECT 0=ALL, 1=PULSE, 2=NOISE, 3=PING, default ALL. |

MOUSE is quarters of a paddle pixel per count. KEYS/SNES are paddle pixels per
simulation step; INVERTY reverses the menu pointer's vertical movement.
BRICKRUN's `[`/`]` gain changes remain session-only. Game physics, menu repeat
and audio clocks are independent. SFXDEMO demonstrates distinct game-local
options: PASSES controls repetitions, EFFECT selects one effect or the full set.
Its added startup line reports the selected values without requiring listening.
The shell searches OS/UTILS automatically; use `GAMES/BRICKRUN` and
`GAMES/SFXDEMO` from the root directory to launch these consumers.

## Authoring a game

1. Add `assets/games/settings/<GAME>.json`, following SFXDEMO or BRICKRUN.
   Set `game`, a nonzero byte `revision`, optional `shared` names, and `options`.
   Each custom option supplies stable `id`, `name`, `type`, `default`, `unit`
   and `description`; integer/boolean options also supply `min`/`max`, choices
   supply an ordered `choices` array. Definitions require 1..12 total options.
2. Run `scripts/build/generate_game_settings.ps1` (or its Make prerequisite
   `game_settings_assets`). It validates definitions, updates the checked-in
   generated `src/apps/common/app_game_profiles.h`, and produces CPU-independent
   `output/generated/settings/*.GSC`. Do not edit generated headers/sidecars.
3. Include `app_game_profiles.h`; instantiate the compact numeric profile and
   load once before starting gameplay. Use SFXDEMO's implementation as an example:

```c
static const app_settings_option options[] = APP_SETTINGS_SFXDEMO_OPTIONS;
static unsigned int values[APP_SETTINGS_SFXDEMO_COUNT], own_mask;
/* Read values[APP_SETTINGS_SFXDEMO_INDEX_PASSES]
 * and values[APP_SETTINGS_SFXDEMO_INDEX_EFFECT]. */
app_settings_load("SFXDEMO", options, APP_SETTINGS_SFXDEMO_COUNT,
                  values, &own_mask, 0);
```

Generated C macro suffixes escape `_` as `_U` and `-` as `_D`; use the identifier
shown in the generated header for IDs containing punctuation.

4. Link `app_game_settings.c` (checked paths), `app_settings_packet.c`,
   `app_settings_read.c`, `app_settings_value.c` and `app_settings_load.c`.
   Add `game_settings_assets` as a build prerequisite and deploy the matching
   sidecar to GAMES. Normal app staging copies the generated sidecars.
   The game links numeric descriptors only, not help text or GAMECFG/FWRITE.
5. Document each option's actual effect, units and limits; apply settings
   explicitly in game logic. The service does not guess what a difficulty or
   volume means. Test two versions of a profile when changing IDs/choices.

`COMMON.json` owns the canonical four shared controls. A game opts into any
subset by name; those IDs/types/bounds/defaults retain their shared meaning.
Custom IDs are **16..255**, scoped to a game. IDs 1..4 are shared controls,
5..15 reserved; IDs and option names must be unique. Names are 1..11 uppercase
letters/digits/underscore with an initial letter. Types are unsigned 16-bit
integer, boolean 0/1, and choice with 1..8 labels (stored as indices 0..7).
Labels are 1..7 uppercase identifier characters; units max 7 printable ASCII
characters and descriptions max 35. Text/file-path/color strings, signed values,
key mapping arrays and graphical settings panels are separate extensions.

Use generated `_INDEX_<name>` constants in consumer logic instead of numeric
array positions. They follow source order without runtime lookup cost.
Never reuse a removed ID for a different meaning. Reordering a profile is safe
because saves use IDs, not array indices. Preserve choice indices too: append
labels, or use a new option ID when changing existing meanings. The revision
byte records provenance; differing revisions alone do not discard valid known
IDs. Current bounds validate each known value. Unknown/removed IDs are skipped;
editing or resetting rewrites only current known overrides, dropping unknowns.
Unknown packet/schema *format versions* are rejected, not guessed.

Loading resolves code defaults, then supported shared IDs from J8GAME.CFG,
then game overrides. Game-local IDs in the common file never apply. The SDK's
optional `inherited` output contains defaults+common before game overrides;
`own_mask` indexes the caller's profile, not persistent IDs. A known out-of-range
value rejects its entire layer, including otherwise valid fields. Both loading
facades use bounded, startup-only nonreentrant scratch; do not call them from
an IRQ or file callback.

## Memory and compatibility

BRICKRUN retains `app_game_settings_load` and its four-byte control structure.
Its intentionally narrow adapter shares the generic packet parser and OS file
reader, but omits full 16-bit profile merging to meet the 6502 stack gate.
Defaults/bounds still come from the same generated definitions. New consumers
use `app_settings_load`. The optional old defaults/merge/version-1 facade delegates to the same packet
reader and lives
in `app_game_settings_v1.c`; existing source users can link it explicitly.
The version-1 save facade delegates to the one shared writer backend.

GAMECFG.COM remains fixed below $4000. GAMECFG.OVL discovers schemas, validates,
encodes and displays; it returns before FWRITE.OVL replaces its $4200..$7CFF
region. The fixed frontend owns the path, packet and writer callback, then
reloads GAMECFG.OVL to display results. This reuses the existing checked overlay
loader and FAT writer, with no private mapper, disk stack, resident ABI change
or additional reserved RAM banks. Deploy the COM/overlay pair together; header
kind, CPU, CRC, bounds and exact layout checks protect loading. The writer API
is for fixed frontends only, never arbitrary game code executing in its window.

Existing 12-byte `J8GS` version-1 files are read, including validation of all
four stored values and mask bits. The next successful GAMECFG update/reset
writes version 2. There is no automatic write during load and no root-directory
fallback. Old readers do not understand version 2: update both games and utility.
The [old format](../completed/games/GAME_SETTINGS_V1.md) remains documented.

## Binary formats

All integers below are explicit little-endian bytes. There are no serialized
native structs, pointers, padding or CPU-dependent widths. XOR of each complete
file is zero; this is accidental-corruption detection, not authentication.

Version-2 CFG contains only overrides, at most 45 bytes:

| Offset | Meaning |
| --- | --- |
| 0..3 | ASCII `J8GS` |
| 4 | Format version 2 |
| 5 | Total length = 9 + 3 * record count |
| 6 | Nonzero schema revision |
| 7 | Override count, 0..12 |
| 8.. | Each record: nonzero stable ID byte, low value byte, high value byte |
| Last | XOR of all preceding bytes |

IDs are unique; reserved IDs 5..15 are invalid even when unknown to the current
profile. Empty RESET files are 9 bytes. The filename supplies the game identity.

GSC metadata format 1 is 17 + 128 * option count bytes, at most 1553:

| Offset | Meaning |
| --- | --- |
| 0..3 | ASCII `J8SC` |
| 4..7 | Format 1, nonzero revision, count 1..12, reserved zero |
| 8..15 | Uppercase game ID, zero padded to eight bytes |
| 16.. | Fixed 128-byte option records, described below |
| Last | XOR of all preceding bytes |

Within each record: byte 0 ID; byte 1 type (0 integer, 1 boolean, 2 choice);
bytes 2..3 minimum, 4..5 maximum, 6..7 default; bytes 8..19 name,
20..27 units, 28..63 description; 64..127 eight 8-byte choice labels.
Text is NUL-terminated within its field; generated unused bytes are zero.
The CLI checks the sidecar's game ID against its normalized filename, validates
all records/names/choices and enforces canonical shared definitions. A game uses
the matching generated numeric profile, so metadata never enters its hot loop.
