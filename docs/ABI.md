# JRE8BOS Current ABI And Memory Map

This document describes the ABI and memory layout that exists today. It is descriptive, not a future design target.

## Build Artifacts

- ROM image:
  - 6502: `output/rom/6502/rom_burn.bin`
  - Z80: `output/rom/z80/rom_burn.bin` padded to 32 KiB, with payload also emitted as `output/rom/z80/rom.bin`
- Loaded system image:
  - 6502 stage zero: `output/6502/stage0.bin`, copied to SD as `STAGE0.BIN`
  - 6502 resident system: `output/6502/system.bin`, copied to SD as `SYSTEM.BIN`
  - Z80 stage zero: `output/z80/stage0.bin`, copied to SD as `STAGE0.BIN`
  - Z80 resident system: `output/z80/system.bin`, copied to SD as `SYSTEM.BIN`
- Transient apps:
  - Shell commands under `OS/`: `HELP.COM`, `TYPE.COM`, `LOAD.COM`, `LABEL.COM`,
    `PWD.COM`, `DIR.COM`, `DATE.COM`, `TOUCH.COM`, `DEL.COM`, `REN.COM`, `ECHO.COM`,
    `MKDIR.COM`, `RMDIR.COM`, `COPY.COM`, `MOVE.COM`, `ATTRIB.COM`, and the
    integer/string/device-profile `BASIC.COM` and modal editor `VI.COM`.
  - BASIC's eight-file private format-13 package is listed in
    [APP_OVERLAYS.md](sdk/APP_OVERLAYS.md); deploy it together.
  - VI uses matching VI.COM/VI.OVL and the shared FWRITE.OVL;
    see [VI.md](apps/VI.md). Private overlays do not change the resident ABI.
  - Stable diagnostics and utilities: `UTILS/HELLO.COM`, `UTILS/LED.COM`,
    `UTILS/LCD.COM`, `UTILS/VERA.COM`, `UTILS/DEBUG.COM`, `UTILS/SD.COM`,
    `UTILS/BANK.COM`, `UTILS/HEXDUMP.COM`, `UTILS/MEM.COM`, `DIAG/BENCH.COM`,
    and `UTILS/INPUT.COM`
  - Sample games: `GAMES/GAME.COM`, with generated `GAMES/GAME.PAL` and
    `GAMES/GAME.SPR` assets

## Build Roles

The build uses one role define per binary kind:

- `JRE8BOS_ROM`: ROM monitor and boot loader.
- `JRE8BOS_STAGE0`: tiny RAM loader that runs after ROM finds the resident image.
  It does not parse FAT; ROM passes it a raw sector list for `SYSTEM.BIN`.
- `JRE8BOS_SYSTEM`: RAM-resident system image.
- `JRE8BOS_APP`: transient `.COM` apps.

Role-specific trimming is derived from those symbols. ROM builds omit LCD and LED support. System builds omit GPIO SD/SPI and VERA asset upload because they run from reclaimed RAM, use VERA SD, and inherit VERA font setup from ROM. Current resident systems accept UART input and always include the shared ATtiny input-adapter path; if the adapter is absent and READY floats/asserts, resident polling backs off after repeated idle or invalid adapter messages. LCD, LED, raw block diagnostics, game-controller tests, and dump-formatting helpers are app-local now instead of resident OS services.

## Boot Model

ROM initializes hardware, attempts to initialize FAT media, searches for the
platform boot file, and loads it to the platform boot load address. ROM finds
`SYSTEM.BIN`, builds a raw sector list from its FAT chain, loads `STAGE0.BIN`,
and jumps to it. Stage zero disables/reclaims ROM, reads the listed sectors into
the platform resident-system address, and jumps to the resident system.

Current system load addresses:

- 6502 stage-zero load: `0x1000`
- 6502 resident system: `0x8100`
- Z80 stage-zero load: `0xE700`
- Z80 resident system: `0x8400`

The 6502 staged model is the current fix for the old one-stage pressure where the
larger resident image ended at `$7FF1`, leaving only 14 bytes below `$8000`.
Current 6502 ROM loads `STAGE0.BIN` at `$1000`; `SYSTEM.BIN` is loaded by stage
zero directly into reclaimed RAM at `$8100`.

Z80 uses the same artifact and handoff model. Its stage zero loads high at
`$E700`, while `SYSTEM.BIN` loads at `$8400`. Z80 stage zero buffers any resident
sectors that would overwrite active stage-zero code and copies that tail into
place from a low-RAM trampoline immediately before jumping to `SYSTEM.BIN`.

If boot fails, ROM remains in a minimal diagnostic monitor. ROM commands currently include:

- `help`
- `boot`
- `media init [vera]`
- `media sector [vera] [lba]`
- `run [addr]`
- `vtest`

Current system images reclaim the boot ROM address range as RAM in stage zero on
both supported platforms, before the resident system is entered. The extra
512 KiB SRAM installed on both current boards is exposed through the banked-
memory ABI. The banking backends are hardware-validated; the `0x002E` object-
write service is exercised by the accepted BASIC/input and VI workflows.
Automated range/ownership/failure checks remain distinct from exhaustive
physical stress testing.

## Boot Services ABI

The boot services ABI is the ROM-provided platform service table. Current
resident system images are RAM-resident after handoff and do not call through
this table.

- ABI version: `0x0004`
- 6502 boot services vector address: `0xFF80`
- Z80 boot services vector address: `0x7E00`
- C declaration: `boot_services_table_t` in `include/boot_services.h`
- 6502 table source: `platform/6502/rom/boot_services_vectors.s`
- Z80 table source: `platform/z80/rom/boot_services_vectors.asm`

The vector order is part of the ABI:

1. `abi_version`
2. `console_init`
3. `console_getc`
4. `console_putc`
5. `vera_init`
6. `vera_putc`
7. `vera_write_reg`
8. `vera_read_reg`
9. `run_program`
10. `dump_registers`

The boot-services table is intentionally limited to low-level bootstrap hooks that are useful while ROM is still mapped. LCD, LED, FAT, SPI/block-device, and richer VERA text services are outside the boot-services table.

In ROM builds, the `boot_*` macros resolve directly to platform functions.
Current resident system images are RAM-resident and do not call back through the
ROM boot-services table after handoff.

## OS ABI

The OS ABI is the resident-system service table used by transient apps.

- ABI version: `0x002F`
- C declaration: `os_vector_table_t` in `include/os.h`
- 6502 OS vector table address: `0x8000`
- 6502 OS machine call address: `0x8078`
- Z80 OS vector table address: `0xFD00`
- Z80 OS machine call address: `0xFD80`

The OS vector order is part of the ABI:

1. `abi_version`
2. `command_line`
3. `console_putc`
4. `console_puts`
5. `console_getline`
6. `console_put_hex8`
7. `console_put_hex16`
8. `console_put_dec16`
9. `file_open_read`
10. `file_read`
11. `file_close`
12. `dir_open`
13. `dir_read`
14. `dir_close`
15. `strcmp`
16. `strchr`
17. `strlen`
18. `strcopy`
19. `parse_hex_byte`
20. `parse_hex_word`
21. `parse_address_arg`
22. `parse_hex_byte_arg`
23. `parse_dec_u8_arg`
24. `parse_number_arg`
25. `parse_number_u8_arg`
26. `get_args`
27. `vera_clear`
28. `vera_putc`
29. `vera_goto`
30. `getcwd`
31. `has_wildcard`
32. `wildcard_match`
33. `path_resolve`
34. `path_has_separator`
35. `path_is_current_drive`
36. `path_strip_current_drive`
37. `path_normalize`
38. `path_split_dir_pattern`
39. `path_join`
40. `mem_get_info`
41. `mem_get_region`
42. `mem_bank_get_info`
43. `fat_invalidate_media_cache`
44. `mem_bank_alloc`
45. `mem_bank_free`
46. `mem_bank_is_allocated`
47. `mem_bank_object_register`
48. `mem_bank_object_get`
49. `mem_bank_object_release`
50. `mem_bank_object_read`
51. `mem_bank_file_read`
52. `input_poll`
53. `mem_bank_object_write`
54. `mem_bank_object_truncate`

LCD, LED, raw block operations, register dumps, and memory dump formatting are not
part of OS ABI `0x001D`. `LCD.COM`, `LED.COM`, `SD.COM`, `DEBUG.COM`,
`HEXDUMP.COM`, and `BANK.COM` link the narrow helpers they need locally.
Low-level FAT lookup/read internals are not exposed to apps. Apps use the
higher-level file, directory, path, create, and current-directory OS vectors
for shared resident services. Unused app-facing vectors for shell
execution, raw console input, file stat, bounded string copy, tokenization, and
directory changes were removed in ABI `0x0014` to keep `SYSTEM.BIN` smaller.
The resident 32-bit decimal print vector was removed in ABI `0x0015`; apps that
need to display 32-bit values keep that formatting code local.
ABI `0x0016` exposes the resident path resolver and path-separator test so
read and write apps share current-directory and `A:` drive handling without
duplicating resolver code in every FAT write command.
ABI `0x0017` adds a resident FAT/media metadata cache invalidation hook. Write
apps notify `SYSTEM.BIN` after successful changes so cached media/free-space data
is recomputed when needed.
ABI `0x0018` changes the resident sequential-read API from one implicit open
file to up to four explicit read-only handles. `file_open_read` writes a handle,
`file_read` takes that handle, and `file_close` closes that handle.
ABI `0x002F` preserves that file handle/count calling convention and widens the
private sequential position/cursor to 32 bits: `file_read` and
`mem_bank_file_read` reach actual EOF above 64 KiB. Each request/count is still
16-bit; catalog object sizes and offsets stay 16-bit. The ROM's stateless
16-bit read interface is unchanged. The resident cursor overlays unused filename
storage through an aligned union, avoiding extra per-handle cursor storage and
per-read copies. New MODPLAY requires this system; older ABI-002E apps remain
compatible with the existing table prefix.

ABI `0x0019` through `0x001C` move the remaining app path helpers into the OS
table, remove resident volume-label/media-info query vectors, and add resident
file create/replace/append calls. `LABEL.COM` carries the local media-info stack
for `label /v`; `DEL.COM`, `REN.COM`, `MKDIR.COM`, `RMDIR.COM`, `COPY.COM`,
`MOVE.COM`, and `ATTRIB.COM` still carry their operation-specific mutation code.
ABI `0x001D` adds the generic banked-memory vectors. The Z80 implementation uses
the validated ATF1504AS 16 KiB window backend; the 6502 implementation reports
unsupported until its GAL/CPLD wiring is built and validated.
ABI `0x001E` extends the bank-info policy metadata: banks `$00-$03` are the
fixed-image overlap, banks `$04-$07` are reserved for OS use, and banks
`$08-$1F` are the default app-accessible extended-memory pool.
ABI `0x001F` adds resident app-bank allocation state through `mem_bank_alloc`,
`mem_bank_free`, and `mem_bank_is_allocated`. This tracks claimed app banks but
does not zero bank contents.
ABI `0x0020` adds a small resident banked-object catalog through
`mem_bank_object_register`, `mem_bank_object_get`, and
`mem_bank_object_release`. The catalog tracks up to four volatile loaded objects,
with up to four banks per object, and releases object-owned banks back to the
app-bank pool. It is RAM-only state and is cleared by reboot or resident OS
initialization.
Registration rejects an object whose declared size exceeds its reserved bank
capacity before claiming any banks; a zero-size object may reserve banks.
ABI `0x0022` adds `mem_bank_object_read`, a bounded block-read helper for
catalog objects. It copies bytes from an object id plus linear offset into a
caller buffer, clamps reads at the object size, and returns the actual byte
count. Apps do not need to translate offsets into bank numbers and in-bank
offsets themselves.
ABI `0x0026` removes the unused `mem_bank_write` bulk-copy vector.
ABI `0x0027` removes raw mapping, byte, and raw-read vectors
from the resident ABI. They are hardware diagnostic/loader operations used only
by `BANK.COM`; its platform helper retains them without making normal apps pay
resident space for them.
ABI `0x0028` adds `mem_bank_file_read`, a safe C file-to-app-bank service. It
maps a validated app bank only for the duration of a resident sequential file
read, then restores flat memory. On the Z80 VERA SD backend the existing
assembly-optimized 512-byte SD payload loop writes directly into the selected
bank-window destination, avoiding a temporary file buffer and a second RAM
copy. The file handle remains resident OS state; callers do not map banks
themselves.
ABI `0x0029` removes the resident `fat_append_file` vector. ABI `0x002A`
removes `fat_write_file_replace` as well. ABI `0x002B` removes the final
resident file-creation vector. `ECHO.COM` carries both redirection paths and
`TOUCH.COM` carries zero-length creation, each with its required local FAT/SD
write stack. This returns all resident FAT mutation code without changing shell
behavior.
ABI `0x002C` adds `input_poll`, a nonblocking C event read for the ATtiny input
adapter. `os_input_event_t` is the fixed four-byte adapter message: type, device,
value low, and value high. It exposes translated keyboard characters/navigation,
raw keyboard events, SNES state changes, and mouse events without exposing the
host bit-banging implementation.

The additive mouse-wheel message is type `0x32`, device `5`, signed two's-
complement delta in `value_lo` and zero in `value_hi`. The sign follows PS/2
(normally positive down/toward user). Rebuild SYSTEM and INPUT with matching
event definitions: an older resident rejects this new type. The vector layout
and ABI version remain unchanged; wheel support is not implied by ABI 0x002E.
Matching firmware also emits raw down/up for printable keys/arrows. Queue/RX
loss is status `0x7F`, device 0, low `0x01`, high 0; retained-input consumers
reset their state on loss. Character/navigation semantics remain unchanged.

ABI `0x002D` extends `input_poll` to serial input and console read-ahead, without
changing vector order or the four-byte event layout. UART characters use
`KEY_CHAR`, device `0`, character in `value_lo`, and zero in `value_hi`.
Supported serial CSI arrows translate to `KEY_NAV` with the existing navigation
codes. A received serial Escape allows one bounded lookahead (about 8.7 ms
at current VGA timing); incomplete prefixes expire into literal Escape. Idle
polls do not wait. See [serial input](sdk/SERIAL_INPUT.md) for clock ownership
and fallback limits. Characters do not distinguish serial from adapter origin.

Polling alternates adapter-first and console-first attempts to avoid starving
either continuously ready source. Console read-ahead retains its FIFO order;
there is no global timestamp order across devices. A null destination consumes
no input. Polling does not invoke the line editor or echo characters.

Ctrl-C is character `0x03`, not asynchronous termination. App-linked
`app_control.*` provides event recognition and latched busy-loop polling; see
[CTRL_C_PLAN.md](completed/CTRL_C_PLAN.md) for rollout limits. Rebuild/deploy matching
system and apps together for serial cancellation.

### Banked App Contract

ABI `0x002F` appends `mem_bank_object_truncate(object_id, size)`. It shrinks a
live object only, preserving its id and data prefix while releasing unused tail
banks and clearing their ownership/allocation bits. Growing or an invalid id
returns BAD_RANGE; a released id returns NOT_FOUND. Same-size truncation succeeds.
Size zero leaves a live empty object with no banks until release. No data copy,
allocation or extra catalog slot is needed. Boundary, prefix, failure and bank
reuse checks run in the shared native bank probe on both CPUs. The C vector and
both BDOS version constants are checked together, and the vector must fit before
the fixed machine-call gate.

ABI `0x002E` appends `mem_bank_object_write(object_id, offset, buffer, length,
bytes_written)` after `input_poll`, preserving the existing table prefix. It
writes only a live catalog object's allocated banks. All sizes/offsets/counts
are unsigned 16-bit bytes. Non-null buffer and count pointers are required,
even for zero-length writes; the count is initialized to zero. The entire
requested range must fit the object's size and bank list: writes are rejected
rather than clipped. A zero-length write at the object end succeeds. Nonempty
source spans must not overlap `$4000-$7FFF` or wrap the 16-bit address space.
Failures return the existing bank status (`BAD_RANGE`, `NOT_FOUND`, backend
status); after a transfer failure the count reports completed chunks. This is
a bounded copy, not an atomic multi-bank transaction. Flat mapping is restored
before returning. The catalog is global, without per-process access control;
apps must operate only on objects they own or intentionally share.

Both current CPU backends implement this service. 6502 writes retain the
16-byte resident bounce/assembly helper. Reads of 1..256 bytes into a destination
wholly below $4000 now use the same resident loop directly; larger/other reads
retain bouncing. Its private zero count denotes 256, not a public zero-length
request. Z80 copies while resident code/stack remain outside the window.
The shared EOF check retains a volatile computed available length to prevent a
current Z80 optimizer high-byte reload error. Public ranges/counts and flat-map
restoration are unchanged; [current scoped evidence](audio/MODPLAY.md) distinguishes
software tests from the accepted scoped physical checks of these refinements.

Banked RAM is a resident-OS-managed data store, not a second directly addressable
heap for transient apps. Both current backends expose 24 app banks (`$08-$1F`)
of 16 KiB each: 384 KiB in total. The original banking backends are hardware-
validated; the new bounded-write path still needs hardware acceptance.

An app that needs banked data should use this lifecycle:

1. Allocate one or more app banks with `mem_bank_alloc`, or let `BANK LOAD`
   allocate them while it loads a file.
2. Register related allocated banks as a volatile object with
   `mem_bank_object_register`. `BANK LOAD <file>` already does this and reports
   the object id.
3. Read object bytes with `mem_bank_object_read` into a caller buffer outside
   `$4000-$7FFF`. The OS maps each physical bank only for the bounded copy and
   restores flat memory before returning.
4. Release the object with `mem_bank_object_release` when it is no longer
   needed. Object-owned banks cannot be freed individually.

`UTILS/VERA.COM` is the first resource-oriented consumer beyond `TYPE @<id>`.
After `BANK LOAD <file>` reports an object id, `VERA RESOURCE INFO <id>` inspects
it and `VERA RESOURCE UPLOAD <id> <vram-address>` streams its bytes to VERA VRAM
through bounded object reads. `VERA RESOURCE RELEASE <id>` releases the catalog
object when the asset is no longer needed. This is the reference disk-to-banked
RAM-to-VRAM workflow for resource-heavy apps; it keeps the physical bank window
and the platform bank register out of application logic.

This lets fixed-address `.COM` apps use data much larger than their own image or
BSS without retaining raw bank pointers. Useful first consumers include text or
asset viewers, resource-heavy games, assemblers/compilers with source or symbol
buffers, indexed data tools, decompression input, and copy/transform staging.
`TYPE @<id>` is the reference consumer.

The current catalog holds four objects with up to four banks each, so one object
is limited to 64 KiB and all state is lost on reboot. `BANK.COM` owns the
platform-specific direct file-to-bank loader; regular apps use the object API.
Apps must not execute from a mapped bank, retain pointers into the bank window,
or rely on a persistent bank selection. Resident executable-overlay services,
relocation and persistent catalog metadata remain future work. BASIC uses
private [app-local overlays](sdk/APP_OVERLAYS.md) without changing this resident ABI.

The resident system installs the OS table and writes a machine-code jump/call gate at `OS_CALL_ADDR` during `os_init()`.

Current call-gate installation:

- Z80: writes `JP os_machine_call_entry` at `0xFD80`
- 6502: writes `JMP os_machine_call_entry` at `0x8078`

## BDOS-Style App Calls

`include/bdos.h` exposes a small CP/M-like call surface for apps.

Current BDOS function numbers:

- `0x00`: `BDOS_FN_GET_VERSION`
- `0x01`: `BDOS_FN_CONSOLE_PUTC`
- `0x02`: `BDOS_FN_CONSOLE_PUTS`
- `0x10`: `BDOS_FN_GET_CMDLINE`
- `0x40`: `BDOS_FN_EXIT`

`BDOS_FN_EXIT` records the transient app return code in the resident system and returns to the
app. Apps that call `app_exit(code)` should return from `transient_main()` after
setting the code. The transient startup no longer forces success after
`transient_main()` returns, so apps that do not call `app_exit()` inherit the shell's
default code of `0`.

6502 app syscall stubs are in `platform/6502/app/app_syscall.s`.

- Call number is passed in `A`.
- `bdos_console_putc` passes the character via `X`.
- `bdos_console_puts` passes the string pointer via `X/Y`.
- Return values use `A/X` for 16-bit values where applicable.

Z80 app syscall stubs are in `platform/z80/app/app_syscall.asm`.

- Call number is passed in `A`.
- Arguments are loaded through the z88dk stack convention into `HL`.
- Return values use `HL`.

The OS vector table is richer than the BDOS call gate. Current apps go through `app_common.h`, which keeps app source independent of the ROM boot services table:

- `app_putc`, `app_puts`, `app_get_version`, command-line, and exit helpers use the BDOS call-gate stubs.
- Shared utilities, file/path helpers, console output, numeric parsing, wildcard matching, current-directory state, and core VERA text calls use the RAM OS vector table.
- LCD, LED, raw block diagnostics, register dumps, and hex dump formatting are app-local. This keeps narrow troubleshooting hardware support out of the resident system image.
- Simple sequential file reads use the `file_open_read`, `file_read`, and
  `file_close` OS vectors. `file_open_read` accepts the same single-drive `A:`
  prefix as the shell and supports nested 8.3 paths. The resident system
  currently supports up to four simultaneous read-only handles.
- File metadata and directory enumeration use `dir_open`, `dir_read`, and
  `dir_close`. Directory enumeration supports the root directory and nested 8.3
  FAT subdirectories on the current single `A:` drive.
- FAT filename support is intentionally 8.3 only for now. Long filename entries
  are not created, and user commands should continue to operate on displayed 8.3
  names until LFN support is explicitly designed.
- The current directory is owned by the resident system and exposed to apps
  through `getcwd`. The resident shell owns `cd`. Relative app file opens use the
  current directory; explicit root paths can use a leading `/` or `\`.
- `path_resolve` is the shared resident helper for resolving app paths against
  the current directory. It accepts the current single `A:` drive, leading `/` or
  `\` for root-relative paths, `.`, `..`, and nested 8.3 paths.
  `path_has_separator` lets apps distinguish leaf-name arguments from directory
  paths without carrying their own slash scanner.
- User numeric arguments use a shared parser: bare numbers are decimal, and a
  leading `$` marks hexadecimal. For example, `10` is decimal ten and `$10` is
  hexadecimal sixteen. Intel HEX record parsing remains raw fixed-width
  hexadecimal.
- Wildcard matching is shared through the OS table. Current matching is
  case-insensitive and supports `*` and `?` against displayed 8.3 names such as
  `HELLO.TXT` or `DIR.2`.
- File metadata includes the raw FAT attribute byte and FAT write date/time.
  Directory listings print timestamp, `<DIR>` or a right-aligned six-character
  size field, and filename. `DIR /ad` filters listings to directories only.
- `TOUCH.COM` creates zero-byte 8.3 files in the current directory, root
  directory, or a nested 8.3 path through its app-local FAT write stack, and
  refuses duplicate names.
- `DEL.COM` deletes normal files with or without allocated clusters, frees the
  FAT cluster chain, supports `*` and `?` wildcard deletion for matching files,
  and refuses directories plus read-only/hidden/system files.
- `REN.COM` renames an existing entry inside the same root/current/nested
  directory and refuses duplicate target names plus read-only/hidden/system/volume
  entries.
- `ECHO.COM <text> > <file>` writes the supplied text plus newline to a new or
  existing 8.3 file. `ECHO.COM <text> >> <file>` appends the text plus newline,
  creating the file if needed. Create/replace/append use the shared app-local FAT services;
  this is still path-based, not a general write-handle API.
- `COPY.COM [/y] <src> <dst> [/y]` streams a normal file to a destination file.
  `COPY.COM [/y] <pattern> <dir> [/y]` copies matching normal files into an
  existing destination directory using the original filenames. By default it
  refuses existing destinations; `/y` replaces normal destination files. It does
  not copy directories and currently denies source files larger than 64 KiB.
- `MOVE.COM [/y] <old> <new> [/y]` moves files by copying to a destination and
  then deleting the source. `MOVE.COM [/y] <pattern> <dir> [/y]` moves matching
  normal files into an existing destination directory using the original
  filenames. By default it refuses existing destinations; `/y` replaces normal
  destination files. It does not move directories.
- `MKDIR.COM` and `RMDIR.COM` create and remove one directory per command under
  an existing root/current/nested 8.3 parent. Subdirectories can grow by linking
  another cluster when they run out of entry slots; the FAT16 root directory
  remains fixed-size.
- Memory-map reporting is exposed through `mem_get_info` and `mem_get_region`.
  Banked-memory capability is exposed through `mem_bank_get_info`. Z80 reports
  the validated 16 KiB `$4000-$7FFF` window with banks `$00-$1F`, OS-reserved
  banks `$04-$07`, and app banks `$08-$1F`; 6502 reports the same conceptual
  layout but marks the backend unsupported. The resident app-bank
  pool is exposed through `mem_bank_alloc`, `mem_bank_free`, and
  `mem_bank_is_allocated`. A small volatile object catalog is exposed through
  `mem_bank_object_register`, `mem_bank_object_get`, and
  `mem_bank_object_release` so apps can find and release banked data loaded by
  earlier transient commands. `mem_bank_object_read` provides the app-facing
  object block read form for buffer-oriented callers and also works for one-byte
  reads by requesting a length of one. Raw bank mapping and inspection remain
  local to `BANK.COM` because they are diagnostics rather than normal app APIs.
- Disk/media reporting is now app-local to `LABEL.COM /v`, not exposed through
  the resident OS table. It reports the current `A:` volume label, FAT type, SD
  card addressing mode, cluster size, total bytes, free bytes, and used bytes.
  This keeps common `DIR.COM` fast and small.
- The current VERA SD backend has no reliable card-change signal, so SD-card
  swaps are handled manually with the resident `media refresh` command.
- Write-capable apps call `fat_invalidate_media_cache` after successful
  filesystem mutations. This keeps the resident free-space cache conservative
  without moving write policy into `SYSTEM.BIN`.
- `LABEL.COM [/v|name]` prints the current `A:` volume label with no argument.
  With a name argument, it writes the FAT volume label through app-local FAT
  write code. `LABEL.COM /v` prints label plus media details. Labels are currently
  1-11 FAT label characters with no spaces, dots, path separators, or drive
  separators.

## Transient App Contract

Transient apps are `.COM`-style programs loaded and invoked by the system shell.

Current transient load addresses:

- 6502: `0x2D00`
- Z80: `0x2D00`

Current transient maximum sizes enforced by the shell:

- 6502: `0x5200` bytes
- Z80: `0x4B00` bytes

Current command-line and cache addresses:

- 6502 command line: `0x8080`
- 6502 transient cache: `0x80E0`
- Z80 command line: `0xFE00`
- Z80 transient cache: `0xFE80`

Command-line max length:

- `TRANSIENT_CMDLINE_MAX`: 96 bytes

Transient cache layout:

- `filename[13]`
- `file_size`
- `valid`

The shell builds a transient filename by uppercasing commands of up to 8 characters and appending `.COM`. For example, `debug dump $6000` searches for `DEBUG.COM`, stores the full command line in the transient command buffer, loads the app, and runs it.

System command names, transient command lookup, and FAT filename lookup are
case-insensitive. Utility command keywords are also case-insensitive, so forms
such as `UTILS\DEBUG REG`, `utils\debug reg`, and mixed case are equivalent.
The shell accepts an optional `A:` drive prefix for the current
single-drive root, such as `DIR A:`, `TYPE A:README.TXT`, `LOAD A:TEST.BIN`, or
`A:DEBUG dump 6000`. Other drive letters are rejected by built-in file commands and
do not resolve as transient commands.

The shell caches the most recently loaded transient app by filename and size. If the next invocation matches, the shell reuses the loaded image and only updates the command line before running.

## 6502 Memory Maps

### ROM Image

Linker config: `platform/6502/rom/rom.cfg`

- Zero page: `0x0000`-`0x00FF`
- RAM: `0x0200`-`0x7FFF`
- ROM: `0x8000`-`0xFFFF`
- Boot services vector segment: `0xFF80`
- CPU vectors: `0xFFFA`
- MMIO regions declared:
  - MMU control: `0xFE00` size `0x0020`
  - 16550 UART: `0xFE20` size `0x0020`
  - 8255 PPI 1: `0xFE40` size `0x0010`
  - 8255 PPI 2: `0xFE50` size `0x0010`
  - VERA: `0xFE60` size `0x0020`

The ROM initializes VERA text assets before booting the loaded system image. This lets `SYSTEM.BIN` omit the font/palette asset payload while still using VERA output after ROM is disabled.

### Stage-Zero Image

Linker config: `platform/6502/stage0/stage0.cfg`

- ROM builds handoff parameters at `0x7000` and a `SYSTEM.BIN` sector list at
  `0x7010`.
- Stage zero starts at `0x1000`, disables/reclaims ROM, reuses the
  ROM-prepared `SYSTEM.BIN` sector list, initializes VERA SD block access from
  RAM, reads the prepared sector list into `0x8100`, and jumps there.
- Stage zero is serial-only for diagnostics and intentionally does not link FAT
  parsing or VERA text rendering.
- Output artifact: `output/6502/stage0.bin`, copied to SD as `STAGE0.BIN`.

### Loaded Resident System Image

Linker config: `platform/6502/sys/system_image.cfg`

- Zero page: `0x0000` size `0x001A`
- System RAM image: starts at `0x8100`, size `0x7800`
- OS vector table: `0x8000`
- OS call gate: `0x8078`
- Transient command line: `0x8080`
- Transient cache: `0x80E0`
- High system BSS/workspace: `0x2800`-`0x37FF`
- System RAM image: may grow up to `0xFDFF`, just below the I/O page.
- System C stack top: `0x7F00`
- Output artifact: `output/6502/system.bin`, copied to SD as `SYSTEM.BIN`
- The 6502 resident system still calls the ROM-reclaim path during startup, but
  stage zero has already reclaimed ROM before entering it.
- The ROM-disable control write is `0x01` to `0xFE00`. The memory CPLD owns the set-only `ROM_DISABLED` state and feeds it back to the CPU GAL.
- The current 6502 GAL source is `src/firmware/IO/6502/6502Decoder.PLD`. Pin 15 receives `ROM_DISABLED`; pins 19, 18, 17, and 16 select MMU control, 16550 UART, reserved 8255 GPIO, and VERA respectively.
- The standalone 6502 system currently uses VERA SD internally for FAT access and omits GPIO SD/SPI code. Raw block access is carried by `SD.COM` as a diagnostic app, not exposed through the OS ABI.
- The stage-zero model separates the low boot loader, resident image, OS vectors,
  transient metadata, low app memory, low system stack, and high-BSS regions.

### Transient App Image

Linker config: `platform/6502/app/transient.cfg`

- Zero page: `0x0000` size `0x001A`
- App RAM image: starts at `0x2D00`, size `0x5200`

## Z80 Memory Maps

### ROM Image

Memory definition: `platform/z80/rom/memory_z80.asm`

- ROM code origin: `0x0000`
- BSS origin: `0x8000`
- Boot services vector table: `0x7E00`
- ROM output is padded to 32 KiB by the makefile/appmake flow.

### Stage-Zero Image

Memory definition: `platform/z80/stage0/stage0_memory.asm`

- Stage-zero code origin: `0xE700`
- Stage-zero stack top: `0x83FF`
- Stage-zero BSS origin: `0xFC00`
- ROM builds handoff parameters at `0x8800` and a `SYSTEM.BIN` sector list at
  `0x8810`.
- Stage zero starts at `0xE700`, disables/reclaims ROM, initializes VERA SD block
  access from RAM, reads the prepared sector list into `0x8400`, buffers any
  sectors that overlap old stage-zero memory, copies that tail from low RAM, and
  jumps there.
- Output artifact: `output/z80/stage0.bin`, copied to SD as `STAGE0.BIN`.

### Loaded Resident System Image

Memory definition: `platform/z80/sys/system_image_memory.asm`

- System code origin: `0x8400`
- System BSS origin: `0x2800`
- System stack top: `0x83FF`
- OS vector table: `0xFD00`
- OS call gate: `0xFD80`
- Transient command line: `0xFE00`
- Transient cache: `0xFE80`
- The Z80 resident system calls the ROM-reclaim path during startup, but stage
  zero has already reclaimed ROM before entering it.
- The Z80 system currently uses VERA SD as its block backend and omits GPIO SD/SPI code and VERA font assets.
- The Z80 system currently accepts UART input plus the shared ATtiny input
  adapter path. The retired direct 8255 PS/2 polling experiment is documented in
  the roadmap; keyboard, controller, and mouse input should use the uniform
  adapter transport shared across CPU platforms.
- Z80 and 6502 VERA SD reads use platform-specific assembly loops for the
  512-byte data payload after the command/token path has succeeded. These are
  linked into ROM, stage zero, the resident system, and app-local SD users.
- Z80 and 6502 VERA SD writes use matching platform-specific assembly loops for
  the 512-byte data payload after the write command and start token. These are
  linked into the resident system and app-local SD write users.
- The current Z80 GAL source is `src/firmware/IO/Z80/Z80Decoder.PLD`. It latches
  ROM-disabled state from any I/O cycle in `$00-$1F`, clears that state on reset,
  and maps RAM over the full 64 KiB CPU address space after the latch is set.
  Software uses an output/write to that low I/O block for clarity, but the GAL
  does not decode the written value or require `/WR`.

### Transient App Image

Memory definition: `platform/z80/app/transient_memory.asm`

- App code origin: `0x2D00`
- App BSS origin: `0x7800`

## Current Shell Commands

The resident system currently provides these built-in commands:

- `cd [dir]`
- `media refresh`
- `status`

External `.COM` commands currently built by the makefile:

- `OS/`: `HELP.COM`, `TYPE.COM`, `LOAD.COM`, `LABEL.COM`, `PWD.COM`,
  `DIR.COM`, `DATE.COM`, `TOUCH.COM`, `DEL.COM`, `REN.COM`, `ECHO.COM`, `MKDIR.COM`,
  `RMDIR.COM`, `COPY.COM`, `MOVE.COM`, and `ATTRIB.COM`.
- `UTILS/`: `HELLO.COM`, `LED.COM`, `LCD.COM`, `VERA.COM`, `DEBUG.COM`,
  `SD.COM`, `BANK.COM`, `HEXDUMP.COM`, `MEM.COM`, `BENCH.COM`, and
  `INPUT.COM`.
- Bare command names search the current directory, then `OS/`, then `UTILS/`.
  Commands containing a path separator use only the explicit path.
- `GAMES/`: `GAME.COM`, an app-local reference for the SD-to-banked-RAM-to-VERA
  asset lifecycle and SNES/keyboard input.

The current file-oriented apps are:

- `TYPE.COM <file|@object>` prints a file through the OS sequential-read API,
  or prints a volatile banked object by id through `mem_bank_object_read`.
- `LOAD.COM <file> <addr>` loads a file to an explicit address. Since this is an
  external app, use `DEBUG RUN <addr>` with an explicit address after loading.
- `LABEL.COM [/v|name]` prints the current `A:` volume label, writes a new label
  when a name is supplied, or prints verbose label/media details with `/v`.
- `PWD.COM` prints the current directory.
- `DATE.COM [/T|MM-DD-[YY]YY]` displays or sets the MCP7940N calendar and time
  through the shared bit-banged I2C layer. Bare `DATE` follows the DOS
  display-and-prompt interaction and also displays time; `/T` displays date/time
  without prompting. `/TIME [HH:MM[:SS]]` displays/prompts or sets 24-hour time.
  `/SQW [1|4096|8192|32768|OFF]` controls MFP and `/STATUS` reports RTC flags.
- `UTILS/I2C.COM` owns line-state, address scan, MCP7940N SRAM read/write,
  receive-phase, and raw MFP diagnostics; these are intentionally outside DATE.
- `DIR.COM [/ad] [A:][DIR|PATTERN]` lists root/current or one 8.3 subdirectory,
  one entry per line, with timestamp, `<DIR>` or right-aligned size, and name.
  `DIR.COM` supports `*` and `?` wildcards, including forms such as `*.COM` and
  `DIR1/*.TXT`. `/ad` lists only directories.
- The shell aliases `LS` to `DIR.COM` and `CAT` to `TYPE.COM` before attempting
  same-name transient lookup, so stale `LS.COM` or `CAT.COM` files on media do
  not override the compatibility aliases.
- `HEXDUMP.COM <file> [len]` dumps file bytes with hexadecimal and ASCII
  columns.
- `CRC32 <file>` prints eight hexadecimal digits and the filename on one line.
  Use `CRC32 DIAG/SIEVE.COM` to compare an installed copy over serial. It
  reads the complete file in small blocks and supports Ctrl-C. The result
  matches Python's `zlib.crc32` and is intended for checking file copies.
  The [CRC RevEng catalogue](https://reveng.sourceforge.io/crc-catalogue/all.htm#crc.cat.crc-32-iso-hdlc),
  maintained by Greg Cook, supplies the CRC-32/ISO-HDLC parameters for
  `src/apps/utils/crc32.c` and the shared `src/apps/common/app_crc32.h` primitive. The table was generated locally from the polynomial.
  No catalogue source code is imported.
  Build both binaries with `make app_6502_CRC32 app_z80_CRC32 OUTDIR=output/experiments/crc32`
  and run `./scripts/test/test_crc32.ps1` against the existing emulator and staged
  guest images. The test covers the standard check string, a file larger than
  64 KiB, an empty file, and a missing file.
- `VERADUMP.COM` is a RAM-resident, read-only VERA firmware flash backup app.
  Its PC receiver handles binary packets and prompts for JP1 selection/restoration.
  It makes no filesystem call while flash is selected and will not return to
  the shell until JP1-open confirmation. [Usage and recovery](hardware/VERA_FLASH_BACKUP.md).
- `VERACOMP.COM` samples VERA register banks, address flags/increments and SPI
  control readback, restores sampled registers before console output and emits
  a CRC-protected report. It uses existing SDK/platform interfaces; no OS ABI
  vector is added. Run from an idle shell with JP1 open throughout.
  [Scope and PC comparison](hardware/VERA_COMPATIBILITY.md).
- `DEBUG.COM run <addr>` runs code at an explicit address as a diagnostic
  operation. This is app-local and not a resident shell built-in or OS ABI vector.
- `VERA.COM` is the app-local VERA diagnostic/demo surface. Current commands
  include `clear`, `echo`, `goto`, `status`, `border`, `color`, `text`, text
  `bars`/`charset`, display `window` status/inset/full/set, `bitmap`
  `bars`/`checker`/`show`, `tile` `demo`/`scroll`, `restore`, `load` to VRAM,
  banked-object `resource` `list`/`info`/`upload`/`release`,
  raw VRAM `poke`/`fill`/`dump`, `palette set`/`palette bars`/`palette load`,
  `sprite` `show`/`move` with optional image address, `sprite`
  `hide`/`bounce`, and PSG `tone`/`noise`/`stop`. These richer hardware tests
  do not add resident OS vectors.
- `TOUCH.COM <file>` creates a zero-byte 8.3 file through its app-local FAT
  write stack and shared resident path resolution.
- `DEL.COM <file|pattern>` deletes normal 8.3 files and frees their FAT cluster
  chains. Wildcard forms such as `DEL *.TMP` are supported for files; directories
  are skipped/refused.
- `REN.COM <old> <new>` renames a root/current/nested 8.3 entry in place.
  The new name may be a bare filename or the same directory path plus a new
  filename, such as `REN DIR1/OLD.TXT DIR1/NEW.TXT`.
- `ECHO.COM <text>` prints text. `ECHO.COM <text> > <file>` creates or replaces
  an 8.3 file containing the text plus a trailing newline. `ECHO.COM <text> >>
  <file>` appends the text plus a trailing newline, creating the file if needed.
  Redirection markers may be separate or attached to the output name, for example
  `ECHO HELLO > NOTE.TXT`, `ECHO HELLO >NOTE.TXT`, or `ECHO AGAIN >>NOTE.TXT`.
- `MKDIR.COM <dir>` creates an empty 8.3 directory under an existing parent.
- `RMDIR.COM <dir>` removes an empty 8.3 directory under an existing parent.
- `COPY.COM [/y] <src> <dst> [/y]` streams a normal file to a destination file.
  `COPY.COM [/y] <pattern> <dir> [/y]` copies matching normal files into an
  existing destination directory using the original filenames. It refuses
  existing destinations unless `/y` is supplied, refuses directories/protected
  destinations, and currently denies source files larger than 64 KiB.
- `MOVE.COM [/y] <old> <new> [/y]` moves a normal file by copying it to the new
  destination and then deleting the original. `MOVE.COM [/y] <pattern> <dir>
  [/y]` moves matching normal files into an existing destination directory using
  the original filenames. It refuses existing destinations unless `/y` is
  supplied, and refuses directories, protected files, and non-`A:` drives.
- `ATTRIB.COM [+r|-r] [+h|-h] [+s|-s] [+a|-a] <file>` displays or changes FAT
  read-only, hidden, system, and archive attributes.
- `MEM.COM [map]` reports visible RAM, ROM-reclaim state, banked-memory status,
  and the current fixed memory regions exposed by the OS memory API.
- `BENCH.COM block|file|dir|math ...` runs controlled benchmark workloads and
  toggles a platform marker during the measured section. The first version
  reports workload counts and is intended for logic-analyzer or scope timing
  until a resident tick counter exists.

`BANK.COM` validates the OS banked-memory ABI. On Z80 its local helper reads,
writes, verifies, and restores raw banked SRAM through the validated ATF1504AS
backend; the resident ABI supplies allocation, ownership, and object reads. Its
default tests use the app bank pool
`$08-$1F`; banks `$04-$07` are reserved for resident OS use. On 6502 it builds
and reports the backend as unsupported until that hardware path is wired.
`BANK POOL`, `BANK ALLOC`, and `BANK FREE <bank>` inspect and mutate the
resident app-bank allocation bitmap. Allocation does not clear SRAM contents and
is not persistent across reboots. A bank owned by a catalog object cannot be
freed directly; use `BANK RELEASE <id>` so the catalog and allocation state stay
consistent.
`BANK.COM` can also stream a file into extended RAM with
`BANK LOAD <file> [bank]` and inspect it with `BANK DUMP <bank> [offset] [len]`.
Without an explicit bank argument, `BANK LOAD <file>` allocates app banks from
the resident pool, registers a volatile catalog object, and prints the object id
plus the bank list it used. `BANK LIST` shows resident catalog objects, and
`BANK RELEASE <id>` releases an object's banks back to the pool.
`BANK ODUMP <id> [offset] [len]` dumps catalog-object bytes through the
object block-read ABI instead of raw bank numbers. With an explicit bank,
`BANK LOAD` writes to consecutive raw banks starting there and does not claim
allocator state or register an object. This is the first app-facing data
workflow for banked RAM. BANK LOAD retains its single-object 65535-byte limit;
ABI 002F sequential reads themselves no longer impose that ceiling. MODPLAY uses
the shared segmented resource adapter for larger files.
`TYPE.COM @<id>` is the first normal app consumer of that catalog path; it
streams a loaded object without knowing the object's physical bank list.
`BANK DUMP <bank> [offset] [len]` uses BANK's local raw helper, while destructive
validation commands use local byte operations so wiring faults are easier to
localize. `BANK WRITE`, `BANK VERIFY`, and `BANK TEST` refuse an allocated bank
range, so they cannot overwrite loaded objects.

`TOUCH.COM` is currently a write-path probe. It creates a zero-byte 8.3 file
in the current directory, root directory, or a nested 8.3 path,
and refuses duplicate names. It does not yet allocate file data clusters.

`DEL.COM` deletes 8.3 files in the current directory, root directory, or a
nested 8.3 path. It supports `*` and `?` wildcard deletion for
files, while refusing directories and read-only/hidden/system files.

`REN.COM` renames entries in place without moving data clusters. The new name must
stay in the same directory as the old path. `MOVE.COM` is file-oriented and uses
copy-then-delete so it can also move files across directories.
COPY/MOVE poll Ctrl-C before each source-sector read and before publication.
`/y` retains the previous destination until the new chain is published; cancelled
unpublished copies preserve both existing files. Self-copy aliases are rejected
by directory-slot identity. Cleanup and MOVE source deletion finish after
publication before another cancellation poll. See the app-linked
[write-service contracts and failure limits](sdk/FILE_WRITE.md).

`ECHO.COM` creates, replaces, or appends to normal 8.3 files through shared
app-local FAT adapters. The optional [write-at service](sdk/FILE_WRITE.md) is
also app-linked. There is no new resident write-handle API, and shell-level
redirection outside `ECHO.COM` is not implemented yet.

Duplicate create/rename targets report `exists` instead of the lower-level
`format` status. Attempts to remove non-empty directories report `notempty`.

`media refresh` reinitializes the VERA SD block backend, reparses FAT, invalidates
cached media metadata, clears the transient command cache, and resets the current
directory to `A:\`. Use it after swapping SD cards without rebooting.

## Current Limitations

- Pointers and addresses are currently treated as 16-bit values throughout the boot services/OS/app ABI.
- Transient `.COM` apps use fixed load addresses.
- There is no relocation format or executable header yet.
- FAT user filenames are limited to 8.3 names. Long filename support is out of
  scope for the current filesystem layer.
- FAT listings display the on-disk write date/time fields. New file and
  directory entries use the validated MCP7940N value for FAT creation,
  last-access, and write fields. File replacement and append refresh write
  date/time. If the RTC is absent, unset, stopped, invalid, or unreadable, the
  write proceeds with `1980-01-01 00:00`; clock failure is never a filesystem
  failure.
- VERA SD media changes are detected manually through `media refresh`; automatic
  card-change detection is deferred unless future hardware or a backend exposes a
  reliable signal or cheap probe.
- The BDOS call gate exposes only a small subset of OS services; richer app services are intentionally routed through `app_common.h` to the RAM OS vector table.
- The banked memory ABI provides a resident app-bank allocator, ownership-safe
  volatile object catalog, object block reads/writes, and safe file-to-app-bank reads.
  `BANK.COM` retains only raw diagnostics. The ABI does not define executable
  bank overlays or persistent banked-object metadata.
- Z80 OS bank `$04` holds the boot/mount sector only while resident FAT
  initialization is active. It is not part of the app-bank allocator; the
  app-bank allocation bitmap and volatile object catalog remain resident
  software state; keeping them there avoids enough paging code to preserve the
  tight Z80 `SYSTEM.BIN` budget.
- The additional SRAM beyond the CPU-visible 64 KiB is currently exposed as
  banked RAM on both current platforms. `BANK.COM` can load, list,
  dump, and release file data in the app bank pool through the volatile resident
  catalog, but there is not yet persistent banked-object metadata.
- The active JRE6502/JREZ80 GALs are CPU-local decode GALs, not complete
  bank-register hardware. Current banking notes are in
  `docs/wiring/complete/CURRENT_GAL_DECODE.md`.
- Both current platforms use a tiny `STAGE0.BIN` plus resident `SYSTEM.BIN`
  model.
- Console routing is only partially abstracted. Output can be routed to serial,
  VERA text, or both by the resident shell. Input is UART-backed on both current
  platforms with the ATtiny input adapter as an additional keyboard-event
  source.

Host input diagnostics retain the existing event/table layout: STATUS/device 0,
value_lo E0, value_hi rejected message type identifies a malformed adapter read.
The next adapter event is the existing INPUT_LOST status (01/00). Clients may
ignore the diagnostic status and retain their normal loss handling. This host
status does not change the ATtiny wire protocol.

The 2026-12-04 [PCM scrub](completed/audio/PCM_PERFORMANCE.md) removes duplicate validation
inside the private object-read chunk and accelerates resident Z80 bank copies.
Public object/bank/range checks, EOF clipping, flat-destination restrictions,
mapping restoration and ABI 002F remain unchanged. BASIC and native PCM share
this implementation; CPU kernels contain no mapping or catalog policy.
