# JRE8BOS Roadmap

This is a working todo list for larger system direction. The current shape is:

- ROM boots from SD, exposes minimal diagnostics, and provides boot-services vectors.
- `SYS.BIN` owns the shell, OS vectors, shared utilities, FAT access, and transient app dispatch.
- `.COM` apps use the OS vector surface instead of linking repeated helper code.

## Memory Banking And ROM Removal

Current state:
- 6502 and Z80 systems both reclaim the boot ROM address space during `SYS.BIN`
  startup.
- Both current systems have 512 KiB SRAM installed, but only the CPU-visible 64 KiB
  address space is used by the OS today.
- VERA SD is the current block backend; GPIO SD/SPI is no longer part of ROM or
  system builds.
- `BANK.COM` is a transient diagnostic scaffold for the planned 16 KiB bank window.
  It documents the command surface using explicit bank arguments, matching the
  stateless `.COM` model, and refuses destructive operations until the hardware
  bank-select backend is enabled.

Todo:
- Add RAM bank switching support for the extra SRAM address lines.
- Define a bank-select hardware path that does not depend on stealing scarce pins
  from the current Z80 or 6502 GALs.
- Turn the current startup-time ROM disable path into a documented memory-control
  service.
- Add memory management so programs can load to arbitrary addresses and support larger/arbitrary sizes.

Recommended next milestone:
1. Define the memory-control ABI and data model without changing app loading yet.
2. Add platform hooks for querying total RAM, fixed RAM, banked window size, and
   current bank state.
3. Pick one common first banked window shape for both platforms, then expose
   platform-specific details behind OS calls.
4. Enable the diagnostic command/app backend so it can select banks, fill/test
   banked RAM, and copy data between fixed RAM and a banked window.
5. Only after the bank hardware and diagnostics are stable, teach the transient
   loader about larger or bank-assisted programs.

Implementation thoughts:
- Define a platform memory-control API in the OS table first. Keep it small: query memory layout, select RAM bank, map/unmap ROM, and copy between banks.
- Make ROM responsible only for loading `SYS.BIN`, installing boot-service entry points somewhere stable, and handing off. If ROM can be unmapped, entry stubs must live in RAM or in a small non-switched page.
- Reserve a fixed low or high RAM page for:
  - boot-services/OS call gates
  - current bank state
  - interrupt/vector trampolines
  - transient command line/cache metadata
- Teach `SYS.BIN` to maintain a memory map with regions such as resident system, transient program, file buffers, banked buffers, and free RAM.
- Replace the single fixed transient load address model with a loader contract:
  - load address
  - entry address
  - required contiguous bytes
  - optional banked pages
  - relocation/format marker if we add one later
- Consider starting with a simple header before going fully general. A small executable header could include magic, ABI version, load address, entry address, minimum OS version, and image size.

Questions to settle:
- Which I/O address should hold the bank/control register on each platform, and can
  the same logical register layout be used for both?
- The first shared target is a 16 KiB banked RAM window, with platform-specific
  decode hidden behind the same command/API surface.
- Do 6502 and Z80 expose compatible bank units, or should the OS present a portable abstraction over platform-specific sizes?
- Should apps be CP/M-style fixed `.COM` images first, with a later extended executable format for arbitrary placement?

## Console/Input/Output Routing

Todo:
- Support console input from serial UART or PS/2 keyboard.
- Expand output routing beyond the initial serial/VERA/both system setting.
- Add PS/2 keyboard hardware/software support.
- Probe boot-time devices and report what was found. Treat the UART as always present, mirror output to VERA when register readback succeeds, and replace unconditional LCD init with a presence check.

Implementation thoughts:
- Split console into device drivers and routing policy:
  - input devices: UART, PS/2 keyboard
  - output devices: UART, VERA text, possibly LCD for diagnostics only
  - console router: active input, active output, mirror output, fallback device
- Extend OS vectors with console device selection and capability queries.
- Keep ROM default conservative: UART first, optionally VERA output if initialized. ROM diagnostics should still work when keyboard/VERA are absent.
- Let `SYS.BIN` own richer console policy, such as:
  - `console in uart|ps2`
  - `console out serial|vera|both`
  - `console status`
- Current first step: system console output defaults to serial and can be switched
  to VERA or mirrored to both from the shell.
- ROM and `SYS.BIN` should use the same console autodetect path so booting from SD can show the same device report on serial and VERA.
- LCD detection likely needs either a safe HD44780 busy/status read with timeout or a platform capability override for write-only wiring.
- PS/2 should probably enter as a driver with scan-code decode isolated from the console router. That lets us later support raw key events as well as translated characters.
- VERA text output should be treated as a console backend, not only an app feature. The current VERA driver already has enough primitives for putc, clear, color, border, and cursor movement.
- VERA can start as a direct character backend. Add a text buffer only if we need redraw, scrollback, richer terminal behavior, or output replay after switching routes.

Questions to settle:
- Should input be single-source only, or should UART and keyboard both feed a shared input queue?
- Do we want ANSI escape handling in the VERA backend, or should shell/apps use explicit OS calls for color/cursor?

## VERA Text Commands

Todo:
- Expand `VERA.COM` with commands for text color and background color.
- Add commands for border/background where the hardware supports it.

Implementation thoughts:
- Short-term commands:
  - `vera clear`
  - `vera echo ...`
  - `vera goto x,y`
  - `vera color fg[,bg]`
  - `vera border color`
  - `vera status`
- The boot-services and OS tables already expose `vera_set_color` and `vera_set_border`. If `vera_set_color` currently only preserves or forces part of the color byte, update the VERA text driver to make foreground/background explicit.
- Use numeric parsing already exposed through OS vectors, and accept both hex and small decimal where useful.
- Consider a shared color parser later if LCD/console/VERA all start needing color-like arguments.

Questions to settle:
- Do we want color names (`red`, `cyan`, `white`) or only numeric values?
- Should `VERA.COM` change the current console output color if VERA is selected as the console backend, or only the VERA device state?

## Game Controller Input

Todo:
- Add SNES controller support after the keyboard console path is usable.
- Provide a portable controller API that can report raw button state and controller presence.

Implementation thoughts:
- Use the existing `snes.s` reference as the hardware template:
  - latch the controller state
  - clock out three bytes per controller
  - read active-low data lines for up to two controllers
- Preserve the useful byte layout from the reference:
  - byte 0: `B/Y/Select/Start/Up/Down/Left/Right`
  - byte 1: `A/X/L/R` plus constant high bits for SNES detection
  - byte 2: presence marker, with `$00` meaning present and `$FF` meaning absent
- Start with a shared C driver that takes platform callbacks for latch, clock, and data lines, mirroring the PS/2 driver shape.
- On 6502, the reference wiring uses VIA2 PA1 latch, PA2 clock, PA3 data1, and PA4 data2. Confirm this does not conflict with the final LCD and PS/2 pin assignments.
- On Z80, pick an 8255 mapping that keeps data pins on inputs and latch/clock on outputs; avoid consuming SPI card-detect/write-protect inputs if possible.

Questions to settle:
- Should controller state be exposed through OS vectors only, or should ROM diagnostics also get a tiny boot-service hook?
- Do we want a polling command/app first, or should controllers feed a system input device abstraction?

## CP/M And DOS Alignment

Current state:
- Built-in command names, transient `.COM` lookup, and FAT filename lookup are
  case-insensitive.
- The system accepts `A:` as the current drive prefix for built-in file commands and
  transient command lookup. Additional drives are not implemented yet.
- External transient commands remain simple fixed-address `.COM` images.
- Apps have a minimal single-open-file sequential read API through the OS vector
  table, proven by `CAT.COM`.
- Apps can query file metadata and enumerate the root directory or one-level 8.3
  FAT subdirectories through OS vectors, proven by `LS.COM`, `LABEL.COM`, and
  `HEXDUMP.COM`.
- File reads now support root files and one-level paths such as `DIR1/1.TXT`;
  there is not yet a current-directory model or nested directory traversal.
- User-facing numeric arguments now share the same convention across ROM, system,
  and apps: bare numbers are decimal, while `$` introduces hexadecimal.
- Transient apps can set a return code through `app_exit(code)`, and the shell can
  report the last code with `status`.

Todo:
- Finish aligning the system model toward CP/M and/or DOS conventions.
- Decide which compatibility concepts are worth preserving and which are only inspiration.

Implementation thoughts:
- Current `.COM` transient apps already resemble CP/M-style command programs. Make that contract explicit:
  - fixed transient load address for classic `.COM`
  - command line buffer provided by OS
  - BDOS-like calls for console, file, and process services
  - return/exit convention
- Keep the boot-services/BDOS distinction:
  - ROM boot services: platform hardware needed for boot and diagnostics
  - BDOS/OS: files, console routing, process loading, command execution, memory services
- Add a Program Segment Prefix-like area only if useful. A small transient metadata block could hold command line, default drive, return code, and file control blocks or handles.
- Decide on file API style:
  - CP/M-like FCBs are simple and retro-authentic.
  - DOS-like handles are easier for larger files and future directories.
  - A hybrid can expose handles in the OS vector table while providing CP/M-like compatibility wrappers later.
- Normalize command behavior:
  - `DIR`, `TYPE`, `LOAD`, `RUN`, external `.COM` commands
  - error text and return codes
  - drive prefix model, even if only `A:` exists initially
- Preserve simple `.COM` apps for small systems, then add an extended executable format for arbitrary load addresses once memory management exists.

Possible next milestones:
1. Keep `ABI.md` current as boot-services vectors, OS vectors, transient memory maps, and `.COM` assumptions change.
2. Expand the current return-code support into a fuller last-error convention with
   named error sources and optional text.
3. Expand the initial read/stat/dir APIs into either CP/M-like FCBs, DOS-like
   handles, or a small hybrid once more than one open file or writable files are
   needed.
4. Add FAT write support for file create/write/close, then directory create/remove.
5. Add a tiny executable header for non-`.COM` programs.
6. Add banked-memory APIs now that both current platforms have ROM reclaim and 512 KiB
   SRAM; keep fixed `.COM` loading until bank diagnostics are proven.

## Additional Processor Ports

Todo:
- Add support for more CPU families.
- Initial candidates:
  - Intel 8088/8086
  - Motorola 68000

Implementation thoughts:
- Keep the current platform split as the template:
  - `platform/<cpu>/common`
  - `platform/<cpu>/rom`
  - `platform/<cpu>/sys`
  - `platform/<cpu>/app`
- Define the portable OS contract before adding more ports. The more stable the boot-services/OS/app ABI is, the less each CPU port has to rediscover.
- 8088/8086 will likely want special attention around segmented memory:
  - decide whether apps see a flat-ish near-memory model or explicit segment:offset services
  - define call gates that can preserve compiler ABI expectations
  - decide whether `.COM` compatibility is a real target or just inspiration
- 68000 will likely be cleaner for flat addressing but needs its own startup, vector table, exception handling, and calling convention glue.
- Avoid baking 16-bit pointer assumptions too deeply into OS structs if 68000 support is a real goal. Where possible, use explicit fixed-width ABI fields or platform-specific vector structs.
- Add a small porting checklist:
  - compiler/toolchain choice
  - ROM linker/memory map
  - loaded system linker/memory map
  - transient app linker/memory map
  - boot-services vector table and call stubs
  - OS call gate and app syscall stubs
  - console driver
  - block device driver
  - interrupt/exception startup

Questions to settle:
- Should all CPU families expose the exact same C structs for boot-services/OS vectors, or should each architecture have a binary ABI with matching semantic operations?
- Is 8088/8086 DOS compatibility an objective, or should JRE8BOS stay its own OS with DOS-like conventions?
- For 68000, do we want to support native larger address spaces immediately, or start with a constrained 16-bit-friendly profile?

## General Cleanup Items

Todo:
- Make trace builds opt-in for release size.
- Add a size report target that prints ROM payload, padded ROM size, `SYS.BIN`, and all `.COM` sizes.
- Keep ROM diagnostics minimal as new system features grow.
- Continue moving repeated app logic behind OS vectors when it clearly saves space.

Implementation thoughts:
- A `make size` or `make report` target would make it easier to see when a refactor helps or hurts.
- Keep ABI versions bumped whenever vectors change.
- Prefer adding new vector entries at the end of structs to reduce churn.
