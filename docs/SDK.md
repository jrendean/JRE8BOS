# JRE8BOS Application SDK

This guide is the practical starting point for a JRE8BOS `.COM` application.
It complements [ABI.md](ABI.md), which remains the authoritative reference
for vector layout, structures, limits, and ABI-version history.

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
`make clean_6502` also removes any stale source-tree `.o` files left by a manual
direct compiler invocation.

Planned 6809, 8088/8086, and 68000 ports are tracked in
[Planned CPU Toolchains](PLANNED_CPU_TOOLCHAINS.md). Compiler discovery support
does not add application targets or establish their binary ABI.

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

Normal apps must treat input and console output as device-agnostic. The OS merges
serial and ATtiny input and mirrors normal console output to serial and VERA.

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

`app_input_poll(os_input_event_t* event)` is nonblocking and returns nonzero
when an event is available. An event has `type`, `device`, `value_lo`, and
`value_hi` fields. The protocol definitions live in
`src/include/driver_input_adapter.h`:

- keyboard character and navigation messages use device `0`;
- SNES ports use devices `1` through `4` and `INPUT_ADAPTER_MSG_SNES_STATE`;
- mouse uses device `5`.

Treat input messages as state or events according to their type. Do not clock
the ATtiny protocol or PS/2/SNES hardware from an app. This keeps a game portable
between the Z80 hardware-validated backend and the future 6502 wiring.

`app_input.h` is the small game-oriented layer over that public API. It defines
the standard SNES bit masks (`APP_SNES_UP`, `APP_SNES_A`, and so on) and
`app_input_snes_state()`, which accepts an input event and updates a caller's
retained state only when the event belongs to the requested SNES port.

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

`app_resource.h` packages that lifecycle for transient apps. Its
`app_resource_load_file()` function opens a file, allocates as many 16 KiB
app banks as needed, uses the resident direct file-to-bank service, and registers
the resulting object. It supports files up to 65535 bytes, the current catalog's
four-bank maximum. Call `app_resource_release()` when the asset is no longer
needed. The helper is app-linked code, so it consumes no resident `SYSTEM.BIN`
space.

## VERA And Asset Conventions

Use the OS console calls for text-mode UI. A graphics app may use the platform
VERA helpers after its own platform abstraction is established. The reusable
app-local layer is `app_vera_gfx.h`: it uploads catalog objects to VRAM, sets
the tested 320x240 4bpp bitmap mode, and configures 8x8 4bpp sprites. Its direct
register backend is isolated in `app_platform_vera.c` for Z80 port I/O and 6502
MMIO. The diagnostic commands in `UTILS/VERA` remain the broad hardware test
surface for sprites, palettes, tiles, bitmap setup, and VRAM transfer behavior.

The validated bitmap test convention is 320x240 4bpp raw data: 38,400 bytes at
VRAM `$10000`, followed by bitmap Layer 0 configuration. VERA has 128 KiB of
VRAM, so an app must reserve addresses for its own bitmap, tile, sprite, palette,
and attribute data. It must also avoid the OS console cursor's private sprite
slot 1 and image data at `$1C020` while the resident text console is active.

## Game Helper And Demo

`GAMES/GAME.COM` is the working reference implementation. It loads a supplied
320x240 4bpp raw bitmap, then its generated `GAMES/GAME.PAL` and
`GAMES/GAME.SPR` assets, through SD to banked-RAM catalog objects and from there
to VERA. It runs a movable sprite over the bitmap and releases all three objects
when it exits.

```text
GAMES/GAME VBITMAP.BIN
```

Controls are SNES port 1 D-pad to move and Start to exit; `W`, `A`, `S`, `D`
and `Q` provide the same test path through keyboard input. `VBITMAP.BIN` is a
user-provided 38,400-byte asset at the SD-card root. The build supplies the
palette and sprite assets under `GAMES/` through
`scripts/generate_game_assets.ps1`.

The demo uses original placeholder assets and mechanics. If an external
open-source example is later used for inspiration, verify its license and
preserve required notices before importing code or art.

## Firmware Sources

Board-programmed sources are separate from host OS/application code:

- `src/firmware/Input/`: ATtiny861A input-adapter firmware.
- `src/firmware/IO/`: active CPU GAL decode sources and generated programming
  artifacts.
- `src/firmware/MMU/`: ATF1504AS memory-management CPLD sources and generated
  programming artifacts.

The ROM stays in `src/rom/` because it is built as part of each platform's host
system image, not programmed as an independent board firmware project.
