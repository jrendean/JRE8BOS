# JRE8BOS Architecture

This document describes the current shape and intended design of JRE8BOS. It is the
high-level map for the project: what each binary is responsible for, how the source
tree is organized, where platform-specific code belongs, and what boundaries should
stay stable as the system grows.

For exact ABI tables, vector addresses, call numbers, memory maps, and transient app
contracts, see [ABI.md](ABI.md). For planned changes and larger design work, see
[ROADMAP.md](ROADMAP.md). For shared development conventions, see
[DEVELOPMENT.md](DEVELOPMENT.md). For app development, see the
[SDK guide](SDK.md).

## Design Goals

JRE8BOS is a small ROM-booted operating environment for homebrew 8-bit systems. The
core design goal is to keep the ROM as small and fixed as possible while allowing the
real operating system to evolve on removable media.

The ROM should only contain:

- hardware initialization required to reach the boot device;
- a small ROM boot-services vector table for low-level bootstrap entry points;
- SD/FAT loading code needed to find and load the system image;
- minimal diagnostic commands useful when the system fails to boot.

The resident system image, `SYSTEM.BIN`, should contain:

- the command shell;
- OS vectors and syscall/BDOS-style services;
- console behavior;
- reusable parsing, string, path, and file-loading helpers;
- FAT/block device read, path, and metadata operations used by commands and apps;
- transient `.COM` app loading and dispatch;
- app-bank allocation, volatile object lifetime, and bounded object reads where
  a platform exposes banked SRAM, including bounded object writes in ABI 0x002E.

Transient apps should stay small. They should call into the resident system
through the OS ABI instead of statically carrying duplicate console, parser,
filesystem, dump, or device support code.

The design is intentionally influenced by CP/M and DOS:

- ROM boot services own the lowest-level machine interface;
- the loaded system owns BDOS-like services and a command processor;
- transient apps are simple `.COM`-style binaries loaded into a known region;
- a stable vector/call table is preferred over direct linking to system internals.

JRE8BOS is not intended to be CP/M-compatible or DOS-compatible at the native ABI
level. The current goal is to borrow useful structure and user-facing conventions
while keeping the implementation small, portable, and recompilable from source for
each supported CPU. Optional compatibility loaders or shims can be explored later,
but they should sit above the native OS model rather than shape it.

Portability is a project goal, but it is not a ban on CPU-specific assembly. The
portable C interfaces should remain the behavioral contract, while platform code may
use assembly for hot loops, startup, memory control, call gates, and hardware access
when measurement shows a real size or speed gain. Those fast paths should stay behind
the same driver, OS ABI, or platform hook used by the portable implementation so apps
and user-visible command behavior do not fork by CPU.

## System Layers

### ROM Boot Services

The ROM is the first-stage runtime. It is built separately for each CPU/platform
and is expected to live in ROM or EEPROM.

Current ROM responsibilities:

- initialize enough hardware to report status and access storage;
- initialize the platform console path;
- install or expose the boot-services vector table;
- provide low-level boot services such as character output, character input,
  VERA register/text calls, and program/system launch support;
- attempt to load the system image from SD/FAT storage;
- fall back to a small diagnostic monitor if the system cannot be loaded.

ROM source lives under [src/rom](../src/rom), with platform-specific support under
`platform/<cpu>/rom`.

The ROM command set is intentionally separate from the system shell command set. ROM
commands should remain focused on boot failure diagnosis: identifying hardware,
checking storage, dumping a little memory, and manually retrying the system boot.

### System Image

`SYSTEM.BIN` is the loaded operating system image. It is the main environment
users and apps interact with after boot.

Current system responsibilities:

- install the OS vector table and syscall entry point;
- provide the shell prompt and built-in commands;
- load and run transient `.COM` apps;
- provide shared console, string, parse, dump, FAT, and block services;
- expose BDOS-style app calls through the app syscall ABI;
- manage command-line passing and transient app cache state;
- on Z80, manage the validated 16 KiB banked-data window without exposing raw
  mapping to normal apps.

System source lives under [src/sys](../src/sys), with the shared console implementation
in [src/console.c](../src/console.c). Platform-specific system startup and call-gate
code lives under `platform/<cpu>/sys`.

### Transient Apps

Apps are `.COM`-style transient programs. They are linked for fixed transient load
addresses today and use per-CPU app startup/syscall stubs.

Current app responsibilities:

- start from the platform app runtime entry point;
- use OS/BDOS calls for console and system services;
- avoid carrying duplicate system helpers where an OS call exists;
- exit back to the system shell through the app ABI.

App source lives under [src/apps](../src/apps). Platform app startup and syscall stubs live
under `platform/<cpu>/app`.

Current example apps include:

- `HELP.COM`
- `HELLO.COM`
- `LED.COM`
- `LCD.COM`
- `DEBUG.COM`
- `SD.COM`
- `VERA.COM`
- `BANK.COM`
- `TYPE.COM`
- `LOAD.COM`
- `LABEL.COM`
- `PWD.COM`
- `DIR.COM`
- `HEXDUMP.COM`
- `TOUCH.COM`
- `DEL.COM`
- `REN.COM`
- `ECHO.COM`
- `MKDIR.COM`
- `RMDIR.COM`
- `MEM.COM`

The system shell keeps compatibility aliases without duplicate transient
binaries: `LS` dispatches to `DIR.COM`, and `CAT` dispatches to `TYPE.COM`.
Aliases take precedence over same-name transient files so stale compatibility
commands on SD media do not change shell behavior.

The current app model is simple and fixed-address. Future memory management work is
tracked in [ROADMAP.md](ROADMAP.md), including arbitrary load locations, arbitrary
program sizes, relocation or headers, and RAM banking.

### Drivers

Reusable hardware and storage support lives under [src/drivers](../src/drivers). Drivers are
used by ROM, system, and apps only where appropriate for that binary's role.

Current driver areas include:

- block device abstraction;
- FAT file access;
- VERA SD card access;
- UART support;
- LCD/HD44780 support;
- LED bank support;
- VERA support.

The intended rule is that ROM should only link the drivers it needs to boot and
diagnose failures. Richer commands and reusable user-facing behavior should move into
`SYSTEM.BIN` or apps.

Drivers may have platform-specific fast paths below their portable public API. The
current Z80 and 6502 VERA SD block drivers use assembly for 512-byte SD read/write
payload loops while keeping command setup, token handling, FAT behavior, and
app-facing calls in the shared C path.

For a peripheral present on multiple CPU platforms, device behavior and register
policy belong in one shared implementation. Platform adapters are limited to
address selection and byte/bulk bus transport (for example, 6502 MMIO versus Z80
port I/O). They must not duplicate initialization sequences, bit-preservation
rules, or higher-level device protocols.

## Boot Flow

The current boot flow is:

1. The CPU starts in the platform ROM runtime.
2. ROM startup initializes C runtime support where needed.
3. ROM platform initialization brings up basic I/O.
4. ROM initializes the console path and available diagnostic devices.
5. ROM exposes the boot-services vector table at the platform-defined address.
6. ROM locates `SYSTEM.BIN`, builds its raw sector list, then loads `STAGE0.BIN`
   from FAT storage.
7. If `STAGE0.BIN` loads successfully, ROM jumps to the stage-zero entry point.
8. If boot fails, ROM remains in the diagnostic monitor.
9. ROM passes a prepared `SYSTEM.BIN` sector list to `STAGE0.BIN`; stage zero
   reclaims ROM, reads the resident system into RAM, and starts it.
10. The resident system initializes the OS vector table and syscall gate, and
   enters the shell.
11. The shell runs built-in commands or loads transient `.COM` apps.

Today the ROM is expected to boot the system from SD card. The system image can then
provide richer file, shell, and app services without requiring the ROM to be rebuilt.

## Source Layout

The source tree is organized by binary role first, then by CPU/platform where needed.

Top-level layout:

```text
apps/                 Transient .COM application sources
docs/wiring/          Hardware wiring plans and pin-map notes
drivers/              Reusable hardware, storage, and filesystem drivers
include/              Shared public headers and ABI declarations
load/                 Loadable/test assembly programs and support material
platform/             CPU/platform-specific startup, memory, and ABI glue
src/                  Shared, ROM, and system C sources
ARCHITECTURE.md       High-level design and code layout
ABI.md                Current ABI, vectors, memory maps, and app contract
ROADMAP.md            Planned features and open design work
```

`src` layout:

```text
src/console.c         Shared console implementation
src/rom/              ROM monitor, ROM boot, and ROM-only commands
src/sys/              Loaded system shell, services, commands, and utilities
```

Platform layout:

```text
platform/6502/common/ Shared 6502 platform C support
platform/6502/rom/    6502 ROM linker config, vectors, runtime, and launch code
platform/6502/sys/    6502 system image startup, config, and OS call entry
platform/6502/app/    6502 transient app startup, config, and syscall stubs

platform/z80/common/  Shared Z80 platform C/assembly support
platform/z80/rom/     Z80 ROM memory model, boot-services vectors, and launch code
platform/z80/sys/     Z80 system image memory/startup and OS call entry
platform/z80/app/     Z80 transient app memory/startup and syscall stubs
```

This split is intentional. Files should live in the narrowest role directory that can
own them:

- `common` for code shared by all binary types on the same CPU/platform;
- `rom` for code/configuration only needed by ROM builds;
- `sys` for code/configuration only needed by `SYSTEM.BIN`;
- `app` for transient app runtime and linker configuration.

## ABI Boundaries

There are two important ABI boundaries:

1. ROM boot services to loaded system.
2. Loaded system to transient apps.

The boot-services ABI is the stable surface provided by ROM. Current resident
system images are self-contained after handoff, so this table is kept small and
focused on bootstrap entry points rather than user-facing system services.

The OS ABI is the stable surface provided by `SYSTEM.BIN`. It lets apps call
console, filesystem, process, and utility services without linking those services
into every app.

The current ABI uses vector tables and platform-specific call gates. The exact
addresses, slot order, call numbers, calling conventions, and memory maps are
documented in [ABI.md](ABI.md).

When adding ABI features:

- append new vector entries where possible;
- avoid changing existing vector order or call numbers;
- document the change in `ABI.md` in the same commit;
- keep app-facing behavior independent of private system function names;
- prefer OS services over app-local duplicated helpers.

## Memory Model

The current system uses fixed memory regions per CPU:

- ROM lives at the platform ROM address range.
- `SYSTEM.BIN` is loaded to a platform-defined resident-system address by
  `STAGE0.BIN`.
- Transient apps are loaded to a platform-defined app load address.
- Command-line and app-cache buffers live near the OS vector/call-gate region.

Exact addresses are documented in [ABI.md](ABI.md).

The current model is simple and easy to reason about, but it has known limitations:

- transient apps must fit in the fixed app area;
- programs are not relocatable;
- there is no program header describing load requirements;
- there is no allocator for arbitrary program placement;
- banked RAM is available for data objects, but not executable overlays;
- ROM reclaim is currently a fixed platform startup action rather than a general
  memory-management service.

The current banked-data model lets apps use the additional SRAM through resident
ownership and read APIs. A future program-metadata design may add arbitrary
placement and executable overlays without forcing every platform into the same
flat-memory layout.

## Build Model

The makefile builds ROMs, system images, apps, and SD-card staging directories.

Common build targets:

```text
make 6502
make z80
make rom_6502
make rom_z80
make validate
make system
make clean
```

`make 6502` or `make z80` cleans that platform's output directory, builds ROM,
stage zero, resident system, apps, then refreshes the matching SD staging folder.
`make system` builds both CPU system images and apps, then stages SD output without
building ROM images.

Current output layout:

```text
output/6502/          6502 ROM, STAGE0.BIN, SYSTEM.BIN, and apps
output/z80/           Z80 ROM, STAGE0.BIN, SYSTEM.BIN, and apps
output/sd/6502/       staged 6502 STAGE0.BIN, SYSTEM.BIN, and apps
output/sd/z80/        staged Z80 STAGE0.BIN, SYSTEM.BIN, and apps
```

The ROM and system builds intentionally use different source lists. This prevents the
ROM from accidentally inheriting full shell/app behavior and helps keep ROM size
controlled.

Debug output is controlled by one make variable and is disabled by default. For
size-sensitive release builds, leave `DEBUGOUTPUT` at `0`. To enable boot/shell
trace output and FAT diagnostics, set `DEBUGOUTPUT=1`.

Example:

```text
make system DEBUGOUTPUT=1
make 6502 DEBUGOUTPUT=1
make z80 DEBUGOUTPUT=1
```

## Storage and Filesystem Model

Storage is accessed through a block-device layer with FAT support above it.

The current boot expectation is:

- ROM initializes the storage path;
- ROM reads FAT media;
- ROM loads the platform stage-zero image from the SD card;
- ROM gives stage zero a raw sector list so stage zero can load `SYSTEM.BIN`
  after reclaiming ROM without carrying FAT code;
- the resident system later provides richer media commands and app loading.

The default tested boot path uses SD card media. VERA SD support is part of the
current storage story. The older GPIO SD/SPI backend has been removed from current
ROM and system builds.

The storage direction is:

- keep only boot-critical file loading in ROM;
- move browsing, diagnostics, app loading, and richer file operations into `SYSTEM.BIN`;
- expose stable filesystem calls through the OS ABI when apps need them.

## Console and Device I/O Model

The current console implementation is shared in `src/console.c`. Platform code
provides the low-level character input/output implementation.

Shell/text-mode output currently mirrors to serial and VERA; console line input
accepts UART and the implemented ATtiny keyboard transport. ABI `0x002D`
extends `input_poll` to serial characters/navigation and console read-ahead as
well as adapter events, alternating source preference. Cooperative cancellation
is app-linked and opt-in; it does not force apps out of active I/O operations.

VERA-focused apps own their graphical display. Serial can take a secondary role
for optional diagnostics/control; graphics, menus, and animations need no serial
equivalent. Implemented app-linked session helpers preserve display ownership,
provide diagnostics without VERA text writes, and restore normal shell policy
on exit. GAME and BASIC consume the shared input/frame/bitmap/PSG services.
VI additionally shares a text buffer, terminal view and checked FAT writer.
Further shared features are tracked in [NEXT_WORK.md](NEXT_WORK.md).

The intended model is for the system to own user-facing console policy while ROM
keeps only the minimum console behavior needed for boot diagnostics.

## Command Model

There are two command environments:

- ROM diagnostic monitor commands.
- System shell commands.

ROM commands live in `src/rom/commands.c`. They should remain minimal and should only
support recovery and diagnosis when `STAGE0.BIN` or `SYSTEM.BIN` cannot boot.

System shell commands live in `src/sys/commands.c`. They may use system services,
shared helpers, FAT operations, and app launching behavior.

External commands are transient `.COM` apps loaded by the system. This keeps optional
features out of the core system image when they do not need to be resident.

The long-term direction is to make built-ins and external commands feel closer to
CP/M/DOS while preserving the small-system constraints.

## Platform Porting Model

Each CPU/platform port needs four classes of support:

- common low-level platform routines;
- ROM startup/linking/vector code;
- system image startup/linking/vector code;
- app startup/linking/syscall code.

The current supported CPU families are:

- 6502;
- Z80.

Planned future CPU families include:

- 8088/8086;
- 68000.

A new platform should start by creating:

```text
platform/<cpu>/common/
platform/<cpu>/rom/
platform/<cpu>/sys/
platform/<cpu>/app/
```

Then it should define:

- memory layout;
- ROM entry/reset behavior;
- boot-services vector table location and call method;
- system load address and OS vector/call-gate location;
- transient app load address and maximum size;
- app syscall stub;
- console and block-device implementations.

Once those pieces exist, the common C sources should compile with as few
CPU-specific branches as possible.

### Platform implementation map

Shared platform-facing C files use the `*_platform_*` naming pattern. When a CPU
needs a role-specific assembly companion, name it `<shared-name>_<cpu>.s` (or
`.asm` for the Z80 toolchain) and place it under the matching
`platform/<cpu>/<role>/` directory. A CPU does not need an empty companion file
when its implementation can use an existing common primitive, but that connection
must be recorded in the shared C file and in this map.

The banked-memory app path is the current example:

| Layer | Shared interface | 6502 implementation | Z80 implementation |
| --- | --- | --- | --- |
| `BANK.COM` bank access | `src/apps/common/app_platform_bank.c` and `.h` | `src/platform/6502/app/app_platform_bank_6502.s` performs each mapped byte access below the bank window because the cc65 software stack overlaps that window | `src/platform/z80/common/io_z80.asm` supplies the port-write primitive; the mapped memory access remains in the shared C file because the Z80 stack is outside the window |
| Resident bank access | `src/sys/memory_control.c` and `src/include/memory_control.h` | `src/platform/6502/sys/memory_bank_6502.s` performs bounded transfers while the window is mapped | The shared C implementation uses `src/platform/z80/common/io_z80.asm` for control-port output and accesses the window directly |

When adding another 8-bit CPU, first implement the shared interface using that
CPU's normal MMIO or port-I/O primitive. Add a role-specific assembly companion
only when its memory map, stack placement, calling convention, or performance
requires one. Also add the source to the corresponding per-platform make variable
or build rule and extend this table.

## Current Limitations

The architecture is already split into ROM, system, app, driver, and platform layers,
but several areas are still intentionally simple.

Known limitations:

- no executable bank-overlay or relocatable-program format yet;
- ROM reclaim is platform startup code rather than an app-visible memory service;
- apps load at fixed addresses;
- apps have fixed maximum sizes;
- no relocatable binary format;
- no app header/metadata format;
- console routing is not yet a first-class system setting;
- VERA text color/background control is still app/command-level work;
- ABI documentation exists, but compatibility policy is still informal;
- CP/M/DOS alignment is convention-level rather than binary compatibility;
- debug-output builds are larger when `DEBUGOUTPUT=1`.

These are not design failures; they are the next boundaries to make explicit as the
system matures.

## Maintenance Rules

Use these rules when changing the architecture:

- Keep ROM minimal.
- Put user-facing shell behavior in `SYSTEM.BIN`, not ROM.
- Put optional commands in apps when they do not need to be resident.
- Put shared app services behind OS calls instead of copying helpers into apps.
- Keep user-visible parsing and error formatting in shared helpers so built-ins and
  `.COM` apps report the same failures for files, paths, and numeric arguments.
- Put CPU-specific startup, memory maps, vectors, and syscall stubs under
  `platform/<cpu>`.
- Use CPU-specific assembly for measured hot paths when it fits behind portable
  driver/platform/ABI boundaries and keeps command semantics aligned.
- Put hardware drivers under `drivers` unless they are purely platform glue.
- Update [ABI.md](ABI.md) whenever addresses, vectors, call numbers, or transient
  contracts change.
- Update [ROADMAP.md](ROADMAP.md) when an architectural limitation becomes planned
  work or gets completed.
- Prefer adding ABI entries over changing existing ones.
- Avoid `#if` branches in shared command code by splitting ROM/system/app ownership.

## Related Documents

- [ABI.md](ABI.md): current ABI, boot-services vectors, OS vectors, memory maps, and app
  contracts.
- [ROADMAP.md](ROADMAP.md): planned memory banking, device routing, VERA commands,
  CP/M/DOS alignment, and additional CPU ports.
- [INTERRUPT_ARCHITECTURE.md](hardware/INTERRUPT_ARCHITECTURE.md): cross-platform interrupt
  source allocation, CPU-specific vector/acknowledge constraints, and staged
  implementation plan.
- [wiring/complete/VERA_WIRING_PLAN.md](wiring/complete/VERA_WIRING_PLAN.md): VERA
  integration notes.
- [wiring/complete/SD_SPI_WIRING_PLAN.md](wiring/complete/SD_SPI_WIRING_PLAN.md): SD/SPI
  wiring notes.
- [completed/KEYBOARD_INTERFACE_PLAN.md](completed/KEYBOARD_INTERFACE_PLAN.md):
  future portable keyboard interface direction.
- [completed/SNES_CONTROLLER_WIRING_PLAN.md](completed/SNES_CONTROLLER_WIRING_PLAN.md):
  SNES controller polling-app wiring notes.
