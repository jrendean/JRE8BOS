Historical version-1 guide and accepted hardware scope, frozen 2026-12-06.
The [current generic service](../../games/GAME_SETTINGS.md) supersedes the deferred design below.

# Shared saved game settings

Implemented for both CPUs as a fixed set of four shared control options, not
yet a generic game-defined configuration system. `GAMECFG.COM` configures shared defaults or per-game
overrides through one SDK format and the existing OS file services/FWRITE
module. BRICKRUN is the first consumer. There are no settings writes during
gameplay and no second FAT implementation.

## Hardware acceptance and directory correction

The user confirms saved 2/4 persists across multiple launches and RESET restores
1/4. This closes the requested physical scenario on both boards. The subsequent
directory correction is covered by native emulator tests; no repeat manual
scenario is requested.

For reference, copy the new `UTILS/GAMECFG.COM` and `GAMES/BRICKRUN.COM` from the matching
staged SD tree. Keep `OS/FWRITE.OVL` installed; it is the same shared module
already used by BASIC/VI, with identical bytes after build-recipe consolidation.

```text
GAMECFG BRICKRUN MOUSE 2 KEYS 7 SNES 3
BRICKRUN
```

The footer should show `MOUSE 2/4`. Quit, launch BRICKRUN again, and confirm it
still starts at 2/4. Keyboard/SNES game movement now uses 7/3 pixels per step;
mouse movement/physics work as before. Then restore inherited defaults:

```text
GAMECFG BRICKRUN RESET
```

This accepted scenario is retained for reference. No repeated audio, old menus or full
five-level playthrough is required. MODPLAY listening/stop is already accepted
on both boards. Automated game hardening is described in [BRICKRUN](../../games/BRICKRUN.md).

## Commands and scope

`GAMECFG <game|COMMON>` lists effective settings. Add one or more `field value`
pairs to save changes; invalid pairs prevent the whole save. `RESET` clears
that layer's overrides, allowing common/code defaults to apply again.

| Field | Range | Code default | BRICKRUN behavior |
| --- | --- | --- | --- |
| MOUSE | 1..4 | 1 | Paddle gain: .25, .5, .75, 1 pixel/count; bounded catch-up |
| KEYS | 1..12 | 5 | Keyboard paddle pixels per simulation step |
| SNES | 1..12 | 5 | SNES paddle pixels per simulation step |
| INVERTY | 0..1 | 1 | Reverse vertical menu-pointer movement when 1 |

For example, `GAMECFG COMMON KEYS 6` changes the inherited keyboard default for
games using the SDK. A game-specific KEYS override continues to win. Speeds do
not change ball physics, tracker clocks or menu held-key repeat policy.
BRICKRUN's `[`/`]` adjustment remains **session-only**; use GAMECFG to change
the saved default. Its menu pointer uses its existing pixel scale, independently
of the paddle gain. A future graphical settings screen can use this same service.

Files are `A:/GAMES/J8GAME.CFG` for common defaults and `A:/GAMES/<game>.CFG` for overrides.
The existing GAMES directory must be present. The root-level files created by
the initial candidate are no longer read or written: move them into GAMES to
retain preferences, or delete them after resetting. No automatic migration or
root-level fallback is performed.

Game IDs are 1..8 letters/digits/underscore/hyphen, normalized to uppercase;
J8GAME is reserved. Absolute paths make settings independent of the current
directory. Missing or invalid files retain the previous valid layer, starting
with code defaults. Unknown versions, bad lengths, checksum failures, unknown
mask bits and out-of-range values are rejected as a whole.

## SDK and memory contract

### How a game selects its settings today

BRICKRUN calls `app_game_settings_load("BRICKRUN", ...)` once at startup. The
SDK starts with code defaults, applies the masked fields from
`GAMES/J8GAME.CFG`, then applies masked fields from `GAMES/BRICKRUN.CFG`.
Only marked fields override the preceding layer. RESET writes an empty override
mask; it does not delete the file or force code defaults over common settings.

`GAMECFG BRICKRUN` lists the four effective values. Running `GAMECFG` without
arguments prints the accepted names and ranges shown above. Multiple field/value
pairs update one layer in one save; other existing overrides remain selected.

The ID selects a filename; GAMECFG does not discover an installed game, inspect
its executable, or ask it which settings it supports. Names, ranges and code
defaults currently live in the shared SDK/utility, not in each game. Any valid
ID can have a file, but a game must explicitly load that ID and use the values
for them to have an effect. BRICKRUN is the only integrated game today. GAMECFG
therefore cannot currently add a game-specific DIFFICULTY, control mapping,
choice list, string or independent range. Games decide how to apply the shared
values; those meanings must be documented as BRICKRUN's are in the table.

- `app_game_settings.h/.c`: defaults, bounds, merge, checked names and byte codec.
- `app_game_settings_load.c`: OS read/close services; no direct disk code. Games
  call this once at startup, not per frame.
- `app_game_settings_save.c`: existing checked overlay loader and
  `FWRITE.OVL.replace_source`. This backend is for **fixed frontends**: caller,
  callbacks and live state must remain below $4000 while the writer occupies
  $4200..$7CFF. GAMECFG's build/map gates enforce that contract. Do not link it
  into arbitrary executing game code in that window.
- `gamecfg.c`: small shared command UI. Existing `app_get_args`/number parsing
  and the single FWRITE build recipe are reused. Save errors are reported;
  effective state is reread afterward. Underlying FAT replacement preserves
  the existing file/commit guarantees and invalidates the resident media cache.

The 12-byte format is architecture-independent: bytes 0..3 `J8GS`, byte 4
version 1, byte 5 length 12, byte 6 override mask (bits MOUSE/KEYS/SNES/INVERTY),
bytes 7..10 the four values, byte 11 XOR of the preceding bytes. This detects
accidental corruption; it is not an authentication format. No native structs,
padding, pointers or endianness-dependent integers are written to disk.

The CFG is binary, despite its extension: it is not an INI/text file and should
be changed with GAMECFG, not VI. The version-1 layout is:

| Byte offset | Meaning |
| --- | --- |
| 0..3 | ASCII `J8GS` (`4A 38 47 53`) |
| 4 | Version: `01` |
| 5 | Total length: `0C` (12 bytes) |
| 6 | Override mask: MOUSE bit 0, KEYS bit 1, SNES bit 2, INVERTY bit 3 |
| 7 | MOUSE value |
| 8 | KEYS value |
| 9 | SNES value |
| 10 | INVERTY value |
| 11 | XOR of bytes 0..10; XOR of the entire packet is zero |

All four stored values must be valid even when their mask bit is clear.
Unselected values do not establish overrides: inherited values are resolved
again when loading. There is no game ID in the payload; the filename supplies it.

### Deferred: game-defined options and discovery

The intended extension is a generic service driven by each game's declarative
settings schema, with one reusable parser/validator/persistence implementation.
GAMECFG should discover supported options, current/inherited/default values,
types, ranges or choices, units and descriptions without linking each game's
logic into the utility. A game should define its own options and supported
shared controls once; game and utility must use the same schema definition.

Before implementing this, choose and document how schema metadata ships beside
the game, stable option IDs and game/schema versions, and a bounded extensible
value format. Define common-versus-game inheritance, reset, unknown/removed
options and version-1 migration. Test two games with different option sets,
range/choice rejection, corrupt/unknown data and failed writes on both CPUs.
Measure schema/code/buffer costs and preserve the fixed writer frontend's
memory contract. This is deferred work, not functionality in the current binary;
do not grow a hard-coded per-game switch table or separate persistence stack.

BRICKRUN excludes unused line/circle drawing and the test-only replay hash from
its native link, keeping their shared implementations for consumers/tests that
use them. It captures only the 16 palette entries it changes, saving 480 bytes
of session RAM. The default SDK capture remains 256 entries. All translation
units must agree on `APP_VERA_SAVE_COLORS`, and a reduced-prefix consumer must
not modify uncaptured entries. Native guest tests verify full palette restoration.

## Reproduction and evidence

```text
make app_6502_GAMECFG app_z80_GAMECFG app_6502_BRICKRUN app_z80_BRICKRUN
scripts/test_game_settings.ps1 -Guest
scripts/test_brickrun.ps1 -Guest
scripts/validate_memory.ps1 -Platform all -AppComs "GAMECFG.COM BRICKRUN.COM"
```

Both production compilers test codec/path/bounds/corruption semantics. Native
guests test persistence across commands and game launches, inherited values,
reset, invalid values, missing writer failure, both inversion directions and
exact keyboard/SNES paddle increments. Only private guest images are changed.
Physical saved-settings acceptance is complete; see
[results](GAME_SETTINGS_RESULTS.csv) and [staged hashes](GAME_SETTINGS_MANIFEST.csv).
