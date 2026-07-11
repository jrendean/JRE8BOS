# JRE8BOS Current ABI And Memory Map

This document describes the ABI and memory layout that exists today. It is descriptive, not a future design target.

## Build Artifacts

- ROM image:
  - 6502: `output/6502/jre8bos.bin`
  - Z80: `output/z80/jre8bos.rom` padded to 32 KiB, with payload also emitted as `output/z80/jre8bos.bin`
- Loaded system image:
  - 6502: `output/6502/sys.bin`
  - Z80: `output/z80/sys.bin`
- Transient apps:
  - `HELLO.COM`, `LED.COM`, `LCD.COM`, `VERA.COM`, `DEBUG.COM`, `MEDIA.COM`, `SD.COM`

## Boot Model

ROM initializes hardware, attempts to initialize FAT media, searches for `SYS.BIN` first and then `SYSTEM.BIN`, loads the system image to the platform system load address, then jumps to it.

Current system load addresses:

- 6502: `0x3000`
- Z80: `0x9000`

If boot fails, ROM remains in a minimal diagnostic monitor. ROM commands currently include:

- `help`
- `boot`
- `media init [gpio|vera]`
- `media sector [gpio|vera] [hex_lba]`
- `run [addr]`
- `vtest`

## BIOS ABI

The BIOS ABI is the ROM-provided platform service table used by `SYS.BIN`.

- ABI version: `0x0002`
- 6502 BIOS vector address: `0xFF80`
- Z80 BIOS vector address: `0x7E00`
- C declaration: `bios_vector_table_t` in `include/bios.h`
- 6502 table source: `platform/6502/rom/bios_vectors.s`
- Z80 table source: `platform/z80/rom/bios_vectors.asm`

The vector order is part of the ABI:

1. `abi_version`
2. `console_init`
3. `console_getc`
4. `console_putc`
5. `lcd_init`
6. `lcd_putc`
7. `lcd_clear`
8. `lcd_goto`
9. `lcd_puts`
10. `vera_init`
11. `vera_putc`
12. `vera_clear`
13. `vera_set_color`
14. `vera_set_border`
15. `vera_goto`
16. `vera_puts`
17. `vera_write_reg`
18. `vera_read_reg`
19. `led_init`
20. `led_count`
21. `led_set`
22. `spi_init`
23. `spi_transfer`
24. `spi_set_cs`
25. `spi_select_bus`
26. `spi_get_bus`
27. `spi_has_card_detect`
28. `spi_has_write_protect`
29. `spi_card_detect`
30. `spi_write_protect`
31. `spi_raw_inputs`
32. `run_program`
33. `dump_registers`
34. `block_set_backend`
35. `block_init`
36. `block_read`
37. `block_is_ready`
38. `block_get_backend`
39. `fat_init`
40. `fat_find_file`
41. `fat_read_file`
42. `fat_read_file_bytes`
43. `fat_list_files`
44. `fat_get_volume_label`
45. `fat_find_file_in_dir`

In ROM builds, the `bios_*` macros resolve directly to platform and driver functions. In `SYSTEM_IMAGE` builds, the same macros dereference the ROM BIOS vector table at `SYSTEM_BIOS_ADDR`.

## OS ABI

The OS ABI is the `SYS.BIN`-provided service table used by transient apps.

- ABI version: `0x0002`
- C declaration: `os_vector_table_t` in `include/os.h`
- 6502 OS vector table address: `0x5F00`
- 6502 OS machine call address: `0x5F40`
- Z80 OS vector table address: `0xBF00`
- Z80 OS machine call address: `0xBF40`

The OS vector order is part of the ABI:

1. `abi_version`
2. `command_line`
3. `exec`
4. `console_getc`
5. `console_putc`
6. `console_puts`
7. `console_getline`
8. `console_put_hex8`
9. `console_put_hex16`
10. `dump_registers`
11. `block_set_backend`
12. `block_init`
13. `block_read`
14. `block_is_ready`
15. `block_get_backend`
16. `fat_find_file`
17. `fat_find_file_in_dir`
18. `fat_read_file_bytes`
19. `fat_list_files`
20. `fat_get_volume_label`
21. `strcmp`
22. `strchr`
23. `strlen`
24. `strncpy`
25. `strcopy`
26. `tokenize`
27. `parse_hex_byte`
28. `parse_hex_word`
29. `parse_address_arg`
30. `parse_hex_byte_arg`
31. `parse_dec_u8_arg`
32. `get_args`
33. `dump_memory_bytes`

`SYS.BIN` installs the OS table and writes a machine-code jump/call gate at `OS_CALL_ADDR` during `os_init()`.

Current call-gate installation:

- Z80: writes `JP os_machine_call_entry` at `0xBF40`
- 6502: writes `JMP os_machine_call_entry` at `0x5F40`

## BDOS-Style App Calls

`include/bdos.h` exposes a small CP/M-like call surface for apps.

Current BDOS function numbers:

- `0x00`: `BDOS_FN_GET_VERSION`
- `0x01`: `BDOS_FN_CONSOLE_PUTC`
- `0x02`: `BDOS_FN_CONSOLE_PUTS`
- `0x10`: `BDOS_FN_GET_CMDLINE`
- `0x40`: `BDOS_FN_EXIT`

6502 app syscall stubs are in `platform/6502/app/app_syscall.s`.

- Call number is passed in `A`.
- `bdos_console_putc` passes the character via `X`.
- `bdos_console_puts` passes the string pointer via `X/Y`.
- Return values use `A/X` for 16-bit values where applicable.

Z80 app syscall stubs are in `platform/z80/app/app_syscall.asm`.

- Call number is passed in `A`.
- Arguments are loaded through the z88dk stack convention into `HL`.
- Return values use `HL`.

The OS vector table is richer than the BDOS call gate. Current apps use both:

- BDOS stubs for a few core functions such as console output, command line, and exit.
- Direct `os->...` vector calls for shared utilities, FAT/block helpers, console hex output, and dump helpers.

## Transient App Contract

Transient apps are `.COM`-style programs loaded and invoked by the system shell.

Current transient load addresses:

- 6502: `0x6000`
- Z80: `0xC000`

Current transient maximum sizes enforced by the shell:

- 6502: `0x2000` bytes
- Z80: `0x1800` bytes

Current command-line and cache addresses:

- 6502 command line: `0x5F80`
- 6502 transient cache: `0x5FE0`
- Z80 command line: `0xBF80`
- Z80 transient cache: `0xBFE0`

Command-line max length:

- `TRANSIENT_CMDLINE_MAX`: 96 bytes

Transient cache layout:

- `filename[13]`
- `file_size`
- `valid`

The shell builds a transient filename by uppercasing commands of up to 8 characters and appending `.COM`. For example, `debug dump 6000` searches for `DEBUG.COM`, stores the full command line in the transient command buffer, loads the app, and runs it.

The shell caches the most recently loaded transient app by filename and size. If the next invocation matches, the shell reuses the loaded image and only updates the command line before running.

## 6502 Memory Maps

### ROM Image

Linker config: `platform/6502/rom/rom.cfg`

- Zero page: `0x0000`-`0x00FF`
- RAM: `0x0200`-`0x7FFF`
- ROM: `0x8000`-`0xFFFF`
- BIOS vector segment: `0xFF80`
- CPU vectors: `0xFFFA`
- MMIO regions declared:
  - VIA1: `0xFE00` size `0x001F`
  - VIA2: `0xFE20` size `0x001F`
  - ACIA1: `0xFE40` size `0x001F`

### Loaded System Image

Linker config: `platform/6502/sys/system_image.cfg`

- Zero page: `0x0000` size `0x001A`
- System RAM image: starts at `0x3000`, size `0x2F00`
- OS vector table: `0x5F00`
- OS call gate: `0x5F40`
- Transient command line: `0x5F80`
- Transient cache: `0x5FE0`

### Transient App Image

Linker config: `platform/6502/app/transient.cfg`

- Zero page: `0x0000` size `0x001A`
- App RAM image: starts at `0x6000`, size `0x2000`

## Z80 Memory Maps

### ROM Image

Memory definition: `platform/z80/rom/memory_z80.asm`

- ROM code origin: `0x0000`
- BSS origin: `0x8000`
- BIOS vector table: `0x7E00`
- ROM output is padded to 32 KiB by the makefile/appmake flow.

### Loaded System Image

Memory definition: `platform/z80/sys/system_image_memory.asm`

- System code origin: `0x9000`
- System BSS origin: `0xD000`
- OS vector table: `0xBF00`
- OS call gate: `0xBF40`
- Transient command line: `0xBF80`
- Transient cache: `0xBFE0`

### Transient App Image

Memory definition: `platform/z80/app/transient_memory.asm`

- App code origin: `0xC000`
- App BSS origin: `0xD800`

## Current Shell Commands

`SYS.BIN` currently provides these built-in commands:

- `help`
- `dir`
- `load <filename> [addr]`
- `type <filename>`
- `run [addr]`

External `.COM` commands currently built by the makefile:

- `HELLO.COM`
- `LED.COM`
- `LCD.COM`
- `VERA.COM`
- `DEBUG.COM`
- `MEDIA.COM`
- `SD.COM`

## Current Limitations

- Pointers and addresses are currently treated as 16-bit values throughout the BIOS/OS/app ABI.
- Transient `.COM` apps use fixed load addresses.
- There is no relocation format or executable header yet.
- The BDOS call gate exposes only a small subset of OS services; most richer services are used through direct `os->...` vector calls.
- No banked memory ABI exists yet.
- Console routing is not abstracted; current console input/output is effectively platform UART-backed, with VERA available through BIOS/app calls rather than as a selectable console backend.
