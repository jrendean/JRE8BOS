# JRE8BOS Application SDK

For games, also follow the [game development rules](games/GAME_DEVELOPMENT.md).

Exact-file consumers can link `src/apps/common/app_file_path.c` and use
`app_file_path_split` from its header. It shares OS lexical normalization and
drive policy, splits a directory and bounded 8.3 leaf, rejects wildcards/empty
leaves, and preserves absolute-root intent from the original argument. DIR and
ATTRIB use it. It opens no iterator; callers own iteration and closure. General
directory/pattern commands continue to use the existing OS path/pattern helpers.

[Shared saved preferences](games/GAME_SETTINGS.md) use game-defined JSON schemas
that generate compact numeric C profiles and GAMES/*.GSC discovery sidecars.
The shared SDK supports 16-bit integer, boolean and choice values, stable IDs,
common inheritance and version-1 migration. BRICKRUN and SFXDEMO demonstrate
different option sets; no game-specific logic is linked into GAMECFG.
Games load once at startup, with no metadata or file work in their frame loop.
See [authoring a game](games/GAME_SETTINGS.md#authoring-a-game) for the source,
link units, bounds, units, meanings and paired deployment contract.

GAMECFG saves through the existing FWRITE module from a fixed frontend below
$4000, after its command/schema overlay returns. Do not link the writer into
game code occupying that overlay window or create separate settings stacks.
The schema batch is accepted on both physical systems; see the
[completed delivery report](completed/games/GAME_SETTINGS_SCHEMA.md).

This guide is the practical starting point for a JRE8BOS `.COM` application.
It complements [ABI.md](ABI.md), which remains the authoritative reference
for vector layout, structures, limits, and ABI-version history.

## BASIC and native applications

BASIC offers a low barrier to writing games and applications. Native
`<game-name>.COM` and other `.COM` programs remain an equally supported path
for developers who need close control of CPU time, memory and hardware.
They do not run through BASIC or inherit its interpreter and private overlay
costs. The existing GAME.COM is one demonstration consumer, not a special
runtime required by native games.

Implement common device behavior once in the shared C app/platform services;
let BASIC bindings and native apps call that implementation directly. Keep
language parsing, numeric/string storage and BASIC-specific module scheduling
inside BASIC. Shared OS/driver optimizations can benefit both paths; parser-only
optimizations do not imply a native-app speedup. Retain low-level platform
interfaces for measured hot paths, with explicit ownership, bounds and cleanup.
Measure helper/call/copy overhead before adding a layer to a native game loop.
Selective processor-specific routines may sit behind the shared C interface
when justified by measurements and the project's assembly approval rules.

## Targets And Build Output

JRE8BOS currently builds for Z80 and 65C02 systems:

```text
make z80
make 6502
```

The resulting SD-card trees are `output/sd/z80/` and `output/sd/6502/`.
Shell commands are copied under `OS/`; diagnostic and validation apps are copied
under `UTILS/`; games are copied under `GAMES/`. Build products, maps, listings, and temporary
cc65 object files are created under `output/`, never at the repository root.
The shared cc65 runner writes explicit objects under per-target folders such
as `output/6502/GAME-objects` or `basic-build/BASIC-objects`, and executes there.
Failed/interrupted builds therefore leave diagnostic artifacts under output.
Both native Make wrappers and BASIC/VI overlay builds use this runner; it needs
no source/output junctions. `scripts/test/test_compiler_paths.ps1` verifies failure
containment, spaced paths and working-directory restoration. Manual compiler
commands must also name their output paths; clean_6502 can remove older source
objects left by legacy commands.

Planned 6809, 8088/8086, and 68000 ports are tracked in
[Planned CPU Toolchains](toolchains/PLANNED_CPU_TOOLCHAINS.md). Compiler discovery support
does not add application targets or establish their binary ABI.

App-local FAT mutation builds use `fat_read.c` for mount/path/cluster helpers.
Root/single-directory compatibility lookups (`fat_find_file` and
`fat_find_file_in_dir`) live in `fat_legacy_lookup.c`, linked by ROM only in normal
builds. A custom C consumer of those functions must link that module explicitly;
normal app reads use resident file handles and `fat_find_path` internally. No
resident ABI service was removed by this source split.

## App Shape

Application source lives in `src/apps/`. Include `app_common.h` and implement
one entry point:

```c
#include "app_common.h"

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    if (argc != 2) {
        app_puts("Usage: hello <name>\n");
        app_exit(1);
        return;
    }
    app_puts("Hello, ");
    app_puts(argv[1]);
    app_putc('\n');
}
```

Add the app name and source list to `makefile` alongside the existing
`APP_NAMES` and `APP_SRCS_*` definitions. The common startup stubs link the app
at its platform's transient address and return to the shell after
`transient_main` returns. Apps are not position-independent and must not assume
they own resident memory.

## Use OS Services

`app_common.h` is the public app-facing surface. Prefer its `app_*` aliases to
direct platform registers or resident symbols:

- Console: `app_putc`, `app_puts`, `app_getline`, and numeric-format helpers.
- Command parsing: `app_get_args`, `app_parse_number_arg`, and string helpers.
- Files: `app_file_open_read`, `app_file_read`, `app_file_close`, and directory
  enumeration helpers.
- Paths: `app_path_resolve`, normalization, wildcard, and current-directory
  helpers.
- Input: `app_input_poll`.
- Banking: `app_mem_bank_*` object and allocation calls.

Text apps can use the app-side [shared file picker](sdk/FILE_PICKER.md), as EDIT,
VI and MODPLAY do. Its checked auxiliary module uses retired boot scratch and
existing directory/path/input services; it adds no resident OS vector. The guide
defines result paths, filtering, cancellation, iterator and display ownership.

Normal apps use OS input and console services. Since ABI `0x002D`,
`app_input_poll` accepts UART characters, supported serial CSI arrows, console
read-ahead, and adapter events with alternating source preference. Serial and
adapter characters use the same device-0 event format. Polling does not echo
input. See [CTRL_C_PLAN.md](completed/CTRL_C_PLAN.md) for cooperative cancellation.

Shell/text-mode output mirrors to serial and VERA. Shared app-linked
[media services](sdk/APP_MEDIA.md) now provide capabilities, retained input/actions,
bounded frame waits, protected graphics-session cleanup, PSG controls and an
optional UART-only diagnostic writer. GAME consumes the first shared slice.
`app_frame_next` (link `app_frame_next.c`) consumes and acknowledges a pending
VSYNC, preserving a deadline crossed during caller work. `app_frame_wait`
instead clears the flag on entry and waits for a fresh one. Both have bounded
poll counts, not millisecond deadlines; neither counts multiple missed frames.
The caller owns input dispatch and must service input even if a frame is already
pending. `app_vera_sprite_move` (link `app_vera_sprite_move.c`) changes only the
four position bytes; image, visibility, size and palette remain unchanged.
Cache unchanged positions and use the full-format setter only when needed.
Its movement now uses shared actions and bounded coordinates, including mouse/
wheel, held-key release and explicit input-loss recovery. Text apps continue
to process original events rather than treating frame state as a text queue.
Graphics apps avoid mirrored output while displaying graphics and restore before
printing errors. This is an app lifecycle contract, not global OS routing.

Native sampled audio is now available through the [MODPLAY proof](audio/MODPLAY.md):
`app_pcm.h` owns a stopped PCM FIFO session, exposes low/empty status and stops
without modifying PSG or IRQ enables. The thin platform writer accepts bounded
bytes only when the caller has reserved FIFO space. `app_pcm_mix.h` supplies a
nonreentrant four-voice, Q8 nearest-neighbor block mixer with 17 volume levels;
`app_mod.h` validates and clocks the limited tracker format. This is app-linked
native code. Native span kernels now accelerate both CPUs behind the same C API;
the C fallback and complete C render remain tested references. Decoder/effects,
bank/cache policy and cleanup stay shared. Link exactly one span backend:
app_pcm_mix_span.c for portable C, or the platform pcm_mix_span_6502.s /
pcm_mix_span_z80.asm. Native rates assume measured kernels; a C-only target
must select a measured sustainable rate. See [measurements](completed/audio/MODPLAY_PERFORMANCE.md).

The current mixer uses 192-frame blocks, 1408/2816 bytes of gain tables on
6502/Z80 and exact
arithmetic shifts for power-of-two gains; its 17 volume levels and signed PCM
results are unchanged. The private span work record is 14 bytes: cache/table/
output pointers at 0/2/4, Q8 phase/step at 6/8, remaining/wrapped at 10/11,
negative-sample bias at 12 and arithmetic shift count at 13. A nonzero shift
selects direct signed scaling; otherwise a null table means mute. With a table,
nonzero bias selects a 128-entry half map, while zero bias selects a complete
256-entry signed map. Native kernels
and the portable reference advance phase identically, including muted voices.
This layout is private, not a new resident OS ABI. The native shift paths patch
one private branch operand per span in writable app RAM; the portable C backend
is required for ROM-only code. Both remain single-producer and nonreentrant.

The PCM scrub changes app-linked source layouts; rebuild SDK consumers. Each
`app_pcm_voice.cache` must point to caller-owned 256-byte storage before an
active voice is mixed, with `cache_valid=0` when retriggering or replacing data.
Inactive voices need no cache. `app_mod_open` binds its own four caches and
resets per-run metadata. Hot effect state is now `song.channel[c]`, a checked
16-byte record. No OS ABI version changes. Gain maps are immutable; there is no
runtime table initialization. The native Z80 MODPLAY build verifies cache and
gain-map page alignment from the final map and omits the portable layout's
255-byte rounding reserve. Do not define `APP_MOD_COMPACT_CACHE` in another app
without providing and checking that placement. See [PCM review](completed/audio/PCM_PERFORMANCE.md).

The shared MOD engine supports tone portamento (3), sine vibrato (4), fine
volume slides (EA/EB) and pattern delay (EE), in addition to its previous effects.
Other E subcommands still fail preflight. Finetune factors are calculated once
per sample during open and adjusted during preparation; sample metadata remains
immutable during playback. The bounded engine does not promise every ProTracker
quirk. See [MODPLAY](audio/MODPLAY.md) for precise scope.
Preparation must precede the first tick: it borrows 128 bytes from the unused
voice-zero cache, eliminating a buffer without a new caller-facing API.

`app_mod_ui.c` is an optional app-linked consumer of the existing OS VERA text
services. Call begin before starting the PCM clock, request one field grant per
observed VSYNC, and step only when audio has spare FIFO time. Grants coalesce;
each permits at most one changed field (four characters), so the complete
18-field scan takes at least 18 frames. End positions the cursor for the
shell. Instrument numbers, volumes, effects and sampled-amplitude bars are
diagnostics, not an RMS/peak meter or sample-accurate playback cursor. No game or
BASIC dependency, resident audio service, or private display driver is added.

A bare shell command can relaunch a cached COM without reloading its initialized
DATA. Put per-run counters/flags in BSS or explicitly reset them at entry; do
not assume a C initializer runs again. MODPLAY's FIFO credit now starts as zero
BSS and acquires its first safe credit through the normal refill path. Regression
checks must use consecutive bare names with no other transient between them;
see DEVELOPMENT.md. This does not change low-RAM placement requirements.
Sampled-audio format is app-linked configuration: define APP_PCM_CHANNELS=2
consistently for the producer, app_pcm.c and app_pcm_mix.c to select stereo;
SDK default 1 preserves mono. app_pcm_mix still takes a frame count, but stereo
output needs twice that storage and contains left-plane bytes followed by right.
Voices 0/3 route left, 1/2 right, with two-voice signed 8-bit headroom per side.
Reserve 2*frames FIFO bytes before app_platform_vera_pcm_write_planar(buffer,
frames), which interleaves L,R. The original raw writer counts bytes, not frames.
Select exactly one planar writer backend: app_pcm_planar.c or the platform
pcm_planar_6502.s / pcm_planar_z80.asm. The C fallback remains a reference;
production rate/space guarantees require measured transport performance.
The format, mixer and ownership settings must agree; changing only the VERA
stereo bit is insufficient. No new resident OS vector or BASIC dependency is
introduced. See [MODPLAY](audio/MODPLAY.md) for the measured native stereo example.
`app_resource_read/write` share a fixed 128-byte workspace below the mapped
window, allowing native caches anywhere in flat RAM. Link
`app_resource_transfer.c` first; MODPLAY's Z80 data section options and map gate
show the placement contract. For throughput-sensitive native PCM, keep the
voice caches below $4000 too: MODPLAY uses BANKDATA on 6502 and enforces the
song/cache end marker on both CPUs, allowing direct OS reads. This avoids
bounce copies without introducing another storage implementation.
Transfers return zero on error, possibly after
prior chunks completed. Do not call concurrently or from an interrupt. Overlay
consumers must keep their existing fixed-workspace contracts unless their own
link layout provides this native helper's required placement.

The reusable app-linked I2C master is declared in `src/include/i2c.h`. Platform
adapters provide drive-low, release, sense, and delay callbacks, keeping the bus
implementation independent of the 8255 and of any particular I2C peripheral.
The validated receiver provides extra target-data setup time during SCL low and
assembles received bits directly into caller storage for reliable cc65 callback
code generation. `src/include/rtc_mcp7940n.h` layers validated date/time,
oscillator, battery, status, and MFP operations over that bus. `DATE.COM` is the
user RTC interface; `UTILS/I2C.COM` contains destructive-but-restored SRAM and
electrical diagnostics. Filesystem code must not copy those diagnostics; the
FAT timestamp provider uses compact CPU-specific register readers, then shared
C validation and packing. Create/update operations use the RTC when it is valid
and fall back to `1980-01-01 00:00` without failing when it is not.
`UTILS/VERA.COM` is deliberately an exception because it is a hardware test and
graphics diagnostic tool.

## Input And SNES

`app_input_poll(os_input_event_t* event)` returns nonzero
when an event is available. An event has `type`, `device`, `value_lo`, and
`value_hi` fields. Idle polls return immediately; a received serial Escape allows a
short bounded lookahead for CSI arrows before emitting literal Escape. See the
[serial input contract](sdk/SERIAL_INPUT.md) for timing and real-time limits.
The protocol definitions live in
`src/include/driver_input_adapter.h`:

- keyboard character and navigation messages use device `0`;
- SNES ports use devices `1` through `4` and `INPUT_ADAPTER_MSG_SNES_STATE`;
- mouse uses device `5`.

The resident OS applies the persistent [wheel direction preference](sdk/INPUT_PREFERENCES.md)
to normalized mouse wheel events. Applications should use that shared policy
rather than adding another inversion. Raw adapter diagnostics retain raw bytes.

Treat input messages as state or events according to their type. Do not clock
the ATtiny protocol or PS/2/SNES hardware from an app. This keeps a game portable
between the accepted Z80 and 6502 backends.

`app_input.h` is the small game-oriented layer over that public API. It defines
the standard SNES bit masks (`APP_SNES_UP`, `APP_SNES_A`, and so on) and
`app_input_snes_state()`, which accepts an input event and updates a caller's
retained state only when the event belongs to the requested SNES port.

## Cooperative Ctrl-C

For Ctrl-C, include `app_control.h` and link `app_control.c`. Interactive apps
test `app_control_event_is_abort(&event)` on events they already polled and
branch to cleanup. Busy commands call `app_control_poll_abort()` at safe
checkpoints; it may discard one unrelated event per call and latches abort.
`app_control_aborted()` inspects that latch without consuming input. Never mix
busy polling with another active input consumer. Return only after releasing
owned resources and restoring display/audio state. The current helpers do not
cancel blocked I/O or interrupt FAT mutations.

COPY/MOVE also check before each 512-byte source read and before directory
publication. Cancellation frees the unpublished chain and preserves any existing
destination and source. `/Y` constructs a replacement before updating the old
directory entry; it never deletes the old destination to make room. Self-copy
is rejected by directory-slot identity, including case/path aliases. After
publication, cleanup and MOVE's source deletion finish before another poll.
Completed files remain committed. Wildcard enumeration and source handles close
on cancellation. FAT is unjournaled: this is not power-loss atomicity, and a
cleanup I/O failure can leave allocated orphan clusters.

The app-linked write contracts and optional write-at service are described in
[file-write services](sdk/FILE_WRITE.md); these require no new resident ABI.

## Banked Resources

Banked RAM is data storage, not executable app memory. On both platforms the app
pool is 24 banks of 16 KiB each, `$08-$1F`. Both Z80 and the manufactured-PCB
6502 system have hardware-validated banking backends.

The 6502 `$4000-$7FFF` window overlaps transient code and the cc65 software
stack. Apps must never map it directly and continue executing C. Resident object
and file transfers use a fixed-RAM bounce buffer, while `BANK.COM` uses a short
low-memory assembly primitive that restores flat memory before returning to C.

Use the allocation/object API rather than raw bank selection:

1. Allocate banks with `app_mem_bank_alloc` and fill them with
   `app_mem_bank_file_read`, or use `BANK LOAD <file>` during diagnostics.
2. Register the associated banks with `app_mem_bank_object_register`.
3. Retrieve bytes with `app_mem_bank_object_read` into a buffer outside the
   bank window.
4. Release the complete object with `app_mem_bank_object_release`.

ABI `0x002E` adds `app_mem_bank_object_write(id, offset, source, length,
&written)` for mutable objects. Writes require the whole byte range to fit;
they are not clipped at EOF. Source spans must stay outside `$4000-$7FFF`
and must not wrap. Supply non-null source/count pointers even for length zero;
check both status and exact count. Partial failures can leave completed chunks
changed. Use a second object and commit by swapping ids when an operation needs
transactional semantics, as BASIC does. See [ABI.md](ABI.md) for the full contract.

Do not retain bank-window pointers, execute from a bank, or rely on a selected
bank after an OS call. The OS maps only long enough for a bounded transfer and
then restores flat memory.

The current reference asset path is:

```text
BANK LOAD VBITMAP.BIN
VERA RESOURCE UPLOAD <object-id> $10000
VERA BITMAP SHOW $10000
```

`UTILS/VERA` proves disk-to-bank-to-VRAM transfers. A real game should perform
the equivalent lifecycle through the app APIs, retain the returned object id for
as long as the asset is needed, and release it before loading another asset.

`app_resource.h` packages that lifecycle for native apps. The legacy
`app_resource_load_file()` adapter (link `app_resource_single.c` and
`app_resource.c`) keeps one <=65535-byte object. The wider `app_resource_file_*`
view uses up to four existing objects, supporting <=262140 bytes without a new
mapper or private FAT implementation. It returns a fresh view; release an old
view before reusing it. Empty segmented files need no bank or catalog slot;
the legacy single-object adapter still registers an empty object. A full-size segment
followed by EOF does not reserve an empty extra object, including when all other
slots are occupied. Loads cancel/close/release owned parts on failure.

Empty or bank-aligned EOF no longer needs a spare bank: on allocation exhaustion,
the shared loader probes EOF through the existing file-read service. If data
remains, it still fails and cleans up. Internal stream callers must close/abandon
the stream on any failure, which may consume one probe byte. Public file loaders
already do this. See [resource EOF recovery](completed/audit/RESOURCE_EOF_RECOVERY.md) for tests,
placement and measured costs; no OS ABI or private mapper is added.

Use `app_resource_file_read/write` for checked 32-bit logical positions and
16-bit transfer lengths; segment splitting handles unaligned 65535-byte
boundaries. `app_resource_file_trim` uses the ABI-002F truncate service on the
last retained object, then releases whole unused tail objects, without copying
or allocating another object. Call `app_resource_file_release` after use.
`app_resource_position.c` supplies the shared bounded split arithmetic.

These helpers are app-linked single-producer code. Their initialized loader
state and the transfer workspace require nonbanked placement below $4000;
MODPLAY's source order/data-section options and memory gates show the required
layout. This applies to the optional legacy loader too, not just the wider
view. Default large-app Z80 DATA/BSS placement is insufficient. Buffers already
below the window transfer directly; other buffers use the safe workspace.
See [MODPLAY](audio/MODPLAY.md) for build/deployment and the [ABI](ABI.md) for the
new system requirement and unchanged per-object limits.

## VERA And Asset Conventions

Use the OS console calls for text-mode UI. A graphics app may use the platform
VERA helpers after its own platform abstraction is established. The reusable
app-local layer is `app_vera_gfx.h`: it uploads catalog objects to VRAM, sets
the tested 320x240 4bpp bitmap mode, and configures 4bpp sprites. The original
`app_vera_sprite_set` retains 8x8/palette-0 behavior; its format variant accepts
VERA's size/palette byte for larger sprites. Its direct
register backend is isolated in `app_platform_vera.c` for Z80 port I/O and 6502
MMIO. The diagnostic commands in `UTILS/VERA` remain the broad hardware test
surface for sprites, palettes, tiles, bitmap setup, and VRAM transfer behavior.

Link `app_vera_assets.c` when using catalog-object uploads and
`app_input_actions.c` when using action mapping; their optional storage and
code are separate from the core graphics and input-state implementations.
`app_bitmap.h` provides checked pixel, line and circle drawing. BASIC now
uses these shared input, frame, bitmap, PSG and session-cleanup services;
see [BASIC_REFERENCE.md](basic/BASIC_REFERENCE.md) for its language bindings.

Bitmap clears also link `app_platform_vera_fill.c`. Its
`app_platform_vera_fill_block` writes exactly 256 DATA0 bytes using the current
VRAM increment; callers own address setup and cancellation checkpoints.
It is available directly to native apps without any BASIC dependency.

The validated bitmap test convention is 320x240 4bpp raw data: 38,400 bytes at
VRAM `$10000`, followed by bitmap Layer 0 configuration. VERA has 128 KiB of
VRAM, so an app must reserve addresses for its own bitmap, tile, sprite, palette,
and attribute data. It must also avoid the OS console cursor's private sprite
slot 1 and image data at `$1C020` while the resident text console is active.

Shared VERA code is partitioned by dependency: `app_vera_transfer.c` owns
addressed byte/stream transfers, `app_vera_sprite.c` owns attribute writes and
app-slot mapping, and `app_vera_gfx.c` owns display/palette/mode operations.
Link the pieces needed by the native app; BASIC bindings use these same bodies.
A graphics session leases sprite zero by default. Pass
`APP_GRAPHICS_OWN_PSG | APP_GRAPHICS_FOUR_SPRITES` to opt into four app slots
(hardware 0,2,3,4), hidden at entry and cleanup. Hardware sprite 1 remains reserved.
Native games may still use direct validated platform/VERA interfaces and their
own explicit ownership policy; no BASIC parser, mailbox or overlay is involved.

## Game Helper And Demo

BASIC's working ASCII SAVE path uses the shared app-local file writer through
a private executable overlay. Apps with similar code pressure can reuse that
C interface after reserving its bounded window; this is not a resident loader
or a new OS service. See [APP_OVERLAYS.md](sdk/APP_OVERLAYS.md) for packaging,
calling/lifetime restrictions and memory validation. BASIC syntax and file
behavior are documented in [BASIC_REFERENCE.md](basic/BASIC_REFERENCE.md).

Shared app-linked headers and implementations are the intended foundation for
both C games and BASIC bindings. Extend the existing input/VERA/resource headers
with focused controls, timing, audio, and session cleanup services; see
[delivery plan](SOFTWARE_DELIVERY_PLAN.md). A BASIC game should call the same
services through language bindings rather than duplicate hardware drivers.

`GAMES/GAME.COM` is a bitmap/sprite/input test, not a finished playable game.
The banner identifies it as `GAME: bitmap/sprite/input demo`. It streams a 320x240
4bpp bitmap (38,400 bytes), 16x16 sprite (128 bytes), and palette (64 bytes) through a
512-byte flat buffer directly to VERA, validating sizes and closing each file
on success/error/cancellation. A dot prints every 4 KiB. It allocates no banks
or catalog objects. The banked-resource API remains available for assets that
need to be retained/reused; BANK/VERA diagnostics test that separate path.

```text
GAMES/GAME VBITMAP.BIN
```

The build also supplies a complete procedural test background, so no external
bitmap is needed for the demo or Ctrl-C tests:

```text
GAMES/GAME GAMES/VBITMAP.BIN
```

With the staged assets installed at the SD root, `GAMES/GAME` also works without
arguments. From inside `GAMES`, run `GAME` or `GAME VBITMAP.BIN`. Companion
palette/sprite files and the default bitmap use root-anchored `/GAMES/` paths;
an explicitly supplied bitmap path follows the current directory normally.
For example, from any directory use `A:\GAMES\GAME A:\GAMES\VBITMAP.BIN`.

Controls are held WASD/arrows, mouse motion/wheel and SNES port 1 D-pad.
Q/Escape or SNES Start/Select exit. Ctrl-C from serial
or the adapter keyboard also exits through cleanup. A user-provided 38,400-byte
bitmap can still be supplied explicitly. The build supplies a generated
`GAMES/VBITMAP.BIN`, palette, and sprite through
`scripts/build/generate_game_assets.ps1`.

Demo 4 uses a larger white diamond with a black outline in sprite palette bank 1.
The image at `$1C100-$1C17F` avoids the shell cursor's reserved `$1C020` image.
Digital directions move four pixels per step; short taps survive a down/up pair
within one step. Mouse motion takes priority over digital movement in that step;
wheel units move four pixels vertically. GAME polls input while waiting for
VSYNC, bounded to eight events and 4,096 status polls. It updates the sprite
without an additional batch of slow adapter reads after the wait. The expected
bitmap has ten columns of 32-pixel squares, seven full 32-pixel rows and a final
16-pixel row; it is not several copies of one picture.

Run `GAMES/GAME /verify` (or `GAME VBITMAP.BIN /verify` inside GAMES) to compare
uploaded bytes against VRAM readback and check live bitmap/sprite state.
Verification checks programmed addresses, upload counter advance, every asset
byte, and live bitmap/sprite state. Reads explicitly program each byte address
with increment disabled; palette snapshots use the same helper. This avoids the
observed Z80 DATA0 read-increment problem. Register comparison masks the read-only
field bit while still checking writable video bits. Verification is slower than
normal loading. The retained evidence and unresolved bus cause are in
[VERA_6502_MMIO_INVESTIGATION.md](completed/hardware/VERA_6502_MMIO_INVESTIGATION.md).
Mismatches report address or register ID, expected value, and actual value.
Register failures print after text recovery; IDs `$80-$87` mean sprite attribute
bytes 0-7. A successful Q/Ctrl-C exit prints
`Verify: assets, mode and sprite readback OK`. This checks bus-visible data,
not rendered pixels. Size/depth/palette fields follow the
[VERA register reference](https://github.com/X16Community/x16-docs/blob/master/X16%20Reference%20-%2009%20-%20VERA%20Programmer%27s%20Reference.md).
Use matching generated assets; required bitmap/sprite/palette sizes are
38,400/128/64 bytes. Old or truncated assets deliberately fail validation.

On exit, the demo restores the snapshot and explicitly reestablishes resident
text mode: scale `$80/$40`, Layer 0 config `$60`, font at `$F000`, scroll zero,
and the boot console's black/soft-white (`$BBB`) palette pair. It clears through
the OS and prints `GAME: returned to text console`. It never uploads over font
or text-map VRAM. `VERA RESTORE` also uses soft white instead of bright `$FFF`.

Hardware acceptance: the user confirms normal GAME on both CPUs, `/verify` on
6502, and successful Z80 verification after the field-bit comparison fix. Q and
Ctrl-C return to the text console. The separate 6502 banked-loader stall and
underlying Z80 read-increment cause are not repaired by GAME's flat streaming
and explicit reads. Keep those follow-ups separate from the accepted demo.

The demo uses original placeholder assets and mechanics. If an external
open-source example is later used for inspiration, verify its license and
preserve required notices before importing code or art.

## VERA Audio Diagnostics

`UTILS/VERA PSG TEST` runs a nominal two-second, channel-0 pulse test near 440 Hz
(assuming a 25 MHz VERA clock), prints expected bytes and clears all PSG channels
on completion, Ctrl-C, mirror mismatch or a missing-VSYNC poll timeout. Optional
`TEST pulse|noise both|left|right` isolates waveform and routing. `PSG STATUS`
reports supported version bytes and the channel-0 VRAM mirror; it does not verify
the actual write-only sound engine or analog output.

Legacy `PSG TONE rawfreq volume` and `PSG NOISE volume` remain continuous until
`PSG STOP`. Frequency is a raw word, not Hz; volume must be 0-63. The module stays
app-linked in `app_vera_psg.c`, with no resident growth. See
[VERA_AUDIO_BRINGUP.md](completed/audio/VERA_AUDIO_BRINGUP.md) for the hardware report, supply
correction, probe points and proposed TL074/LM324 line-buffer options.

## Text editing

Bitmap HUD/label text uses the shared `app_bitmap_text.h` C API, also consumed
by BASIC TEXT. It paints 8x8 glyphs in the owned 320x240 bitmap without replacing
the console font or palette. See [APP_MEDIA.md](sdk/APP_MEDIA.md) for coordinates,
clipping, cancellation and the TEXTDEMO example. It adds no resident service.

VI.COM and EDIT.COM use shared app-linked text editing helpers: app_text_buffer.*
provides a bounded gap buffer over a caller-supplied storage transfer callback;
app_terminal.* provides a VERA/ANSI text view with a platform UART backend.
The shared app_editor model/search/buffers own bounded editing transactions;
app_editor_app owns bank lifetimes, checked module transitions and saves.
The two UIs are policies over this core, not duplicate editor implementations.
EDIT's DOS-style view stores its row shadow in the existing owned object and
streams colored text through the shared VERA transport. Mouse motion updates
only its inverted text cell. Nonlocal insertions/save preparation use ELIB;
contiguous typing remains in the UI. See the measured budgets in EDIT's guide.
Neither adds resident services. See [VI](apps/VI.md) and [EDIT](apps/EDIT.md)
for keys, limits, deployment and scoped hardware checks.

## Firmware Sources

Board-programmed sources are separate from host OS/application code:

- `src/firmware/Input/`: ATtiny861A input-adapter firmware.
- `src/firmware/IO/`: active CPU GAL decode sources and generated programming
  artifacts.
- `src/firmware/MMU/`: ATF1504AS memory-management CPLD sources and generated
  programming artifacts.

The ROM stays in `src/rom/` because it is built as part of each platform's host
system image, not programmed as an independent board firmware project.

## Sequential text records

Native apps can link `app_text_read.c` and include `app_text_read.h`; BASIC's
file overlay uses the same helper. Open a normal OS read handle, zero an
`app_text_reader`, then call `app_text_read_line(handle,&reader,buffer,limit,
&length,checkpoint)`. Its 67-byte caller-owned state includes a 64-byte read-ahead
buffer. Keep state and destination outside mapped bank windows during calls.

`APP_TEXT_OK` supplies a record length without a terminator or added NUL.
`APP_TEXT_EOF` means no record; IO, LONG and BREAK report failure, with length
zero and potentially modified output bytes. CR, LF and CRLF delimit records;
a final unterminated record and embedded binary bytes are retained. Zero the
reader on every new handle. Close the OS handle on every exit path.

`app_text_peek` returns an unsigned next byte or a negative status. Successful
record reads prime lookahead, so EOF inspection is already buffered. Cancellation
is checked before each OS refill; callers needing an immediate operation-boundary
check should check there too. File offsets may advance on failed operations;
callers must define their own recovery/commit contract. This app-linked C helper
adds no resident ABI or BASIC dependency, and native games call it directly.

Native games can link app_random.c and include app_random.h for the same deterministic 16-bit generator as BASIC. Callers own an unsigned-int state; zero seeds map to one. app_random_next updates that state and returns the next 16-bit value. No interpreter or resident ABI is involved.

## BASIC and native service boundaries

Use resident OS interfaces where they exist: console, file reads, directories,
input polling and bank allocation/registration/transfers. BASIC-specific files
should implement language syntax, interpreter state and thin adapters. Shared
app-linked graphics, PSG, text, scrolling and asset helpers are also available
to native games directly, without an interpreter or mandatory OS round trip.
FWRITE remains a common app overlay until a resident write API exists; it uses
the shared FAT sources rather than a BASIC-specific filesystem. Overlay builds
may contain repeated compiled helpers; keep their maintained source shared.

Native apps can link app_bitmap_scroll.c and app_platform_vera_fill.c for
app_bitmap_scroll_up(pixels,color,checkpoint): a 320x240 4bpp bitmap copy upward
by 1..240 pixel rows, with an exposed-area fill. It supports incrementing and
stalled DATA0 reads, checks cancellation every 256 bytes and leaves partial
output on cancellation. The caller owns the surface and both VERA address ports.
This full-surface copy is distinct from a hardware scrolling/camera facility.

Native sprite loaders can link app_sprite_visibility.c and call
app_vera_hide_app_sprites(count) for up to four leased slots, preserving the
OS cursor slot. app_sprite_load_16 performs only the checked 128-byte transfer;
callers own visibility and enable sprites only after a successful load. BASIC
uses these same helpers for its four image resources and four instances.
## Finite PSG effects

Link app_psg_effect.c with the existing PSG/VERA backend for caller-owned,
nonblocking effect state. Call init once, start with an immutable step array,
tick with elapsed units and stop on every exit/error/cancellation path. A state
owns one channel; callers arbitrate channels when running several states or raw
PSG writes. Completion clears only that channel. No BASIC or resident ABI is
required. app_psg_presets.c supplies three two-step resources shared with BASIC:
IDs 1 pulse, 2 noise, 3 stereo ping. See [PSG_EFFECTS](completed/PSG_EFFECTS.md) for timing,
limits, reproduction commands and recorded both-board physical acceptance. GAMES/SFXDEMO.COM
is the direct native consumer and returns to the shell automatically or on Ctrl-C.
`app_bitmap_rect` (app_bitmap_rect.c plus the existing bitmap/VERA helpers) fills
an opaque on-screen rectangle on the shared 320x240 4bpp surface. Width/height
must be nonzero, the whole rectangle must fit, and color must be 0..15. Invalid
arguments return zero before writes; cancellation can leave a partial fill.
Adjacent packed nibbles are preserved; cancellation is checked once per row.
[BRICK RUN](games/BRICKRUN.md) is a native game consumer of these and the existing
input/session/text/sprite/frame/PSG services, without BASIC or a new resident ABI.
The rectangle fill links app_platform_vera_span.c for bounded DATA0 bulk writes. It is separate from the fixed 256-byte clear helper so tight overlay users do not acquire unused code. Count zero is a no-op; the backend uses existing Z80 I/O transport or unindexed 6502 stores. Both-compiler pixel/guard fixtures and the native game contact probe cover the service.
