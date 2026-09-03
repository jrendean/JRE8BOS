# JRE8BOS Application SDK

This guide is the practical starting point for a JRE8BOS `.COM` application.
It complements [ABI.md](../ABI.md), which remains the authoritative reference
for vector layout, structures, limits, and ABI-version history.

## Targets And Build Output

JRE8BOS currently builds for Z80 and 65C02 systems:

```text
make z80
make 6502
```

The resulting SD-card trees are `output/sd/z80/` and `output/sd/6502/`.
Root commands are copied to the root of that tree; diagnostic and validation
apps are copied under `UTIL/`. Build products, maps, listings, and temporary
cc65 object files are created under `output/`, never at the repository root.
`make clean_6502` also removes any stale source-tree `.o` files left by a manual
direct compiler invocation.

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
`UTIL/VERA.COM` is deliberately an exception because it is a hardware test and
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

## Banked Resources

Banked RAM is data storage, not executable app memory. On validated Z80 hardware
the app pool is 24 banks of 16 KiB each, `$08-$1F`; the same API builds on 6502
and reports unsupported until its memory card is wired.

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

`UTIL/VERA` proves disk-to-bank-to-VRAM transfers. A real game should perform
the equivalent lifecycle through the app APIs, retain the returned object id for
as long as the asset is needed, and release it before loading another asset.

## VERA And Asset Conventions

Use the OS console calls for text-mode UI. A graphics app may use the platform
VERA helpers after its own platform abstraction is established; the diagnostic
commands in `UTIL/VERA` document tested register modes, sprite attributes,
palettes, tile maps, bitmap setup, and VRAM transfer behavior.

The validated bitmap test convention is 320x240 4bpp raw data: 38,400 bytes at
VRAM `$10000`, followed by bitmap Layer 0 configuration. VERA has 128 KiB of
VRAM, so an app must reserve addresses for its own bitmap, tile, sprite, palette,
and attribute data. It must also avoid the OS console cursor's private sprite
slot 1 and image data at `$1C020` while the resident text console is active.

## First Sample Game Plan

The intended sample is a small single-screen sprite game, implemented after the
SDK surface is exercised by a normal app. It will:

1. poll SNES state through `app_input_poll`;
2. load raw sprite/tile/palette assets from SD into catalog objects;
3. upload each object to reserved VERA VRAM during a loading phase;
4. run its frame loop from fixed transient RAM while assets remain banked for
   reloads or level changes;
5. release objects when changing scenes or exiting.

Start with original placeholder assets and mechanics. If an external open-source
example is later used for inspiration, verify its license and preserve required
notices before importing code or art.

## Firmware Sources

Board-programmed sources are separate from host OS/application code:

- `src/firmware/attiny/input_adapter/`: ATtiny861A input-adapter firmware.
- `src/firmware/gal/`: active CPU GALs and MemoryCard ATF1504AS sources and
  generated programming artifacts.

The ROM stays in `src/rom/` because it is built as part of each platform's host
system image, not programmed as an independent board firmware project.
