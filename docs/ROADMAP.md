# JRE8BOS Roadmap

This is a working todo list for larger system direction. The current shape is:

- ROM boots from SD, exposes minimal diagnostics, and provides boot-services vectors.
- `SYSTEM.BIN` owns the shell, OS vectors, shared utilities, FAT access, and transient app dispatch.
- `.COM` apps use the OS vector surface instead of linking repeated helper code.

## Current Focus

Status as of the current filesystem/memory checkpoint:

- Z80 has validated the recent FAT write-management additions, including
  `MKDIR.COM` and `RMDIR.COM`.
- 6502 and Z80 have both validated the common staged loader on hardware.
- Both 6502 and Z80 now use an SD-loaded `STAGE0.BIN`. ROM finds `SYSTEM.BIN`,
  builds a raw sector list from its FAT chain, loads `STAGE0.BIN`, and jumps to
  it. Stage zero reclaims ROM, reads `SYSTEM.BIN` directly into the resident load
  address, and jumps to it.
- Current size report: 6502 `STAGE0.BIN` is 5538 bytes and runs at
  `$1000-$25A1`, leaving 19038 bytes before the sector list at `$7000`. 6502
  stage-zero scratch/high-BSS is kept at `$2600-$2BFF` so the active loader
  cannot be overwritten by the resident sector load. 6502
  resident `SYSTEM.BIN` is 31919 bytes and runs at `$8100-$FDAE`, leaving 81
  bytes before the I/O page at `$FE00`. Z80 `STAGE0.BIN` is 4893 bytes and runs
  at `$E700-$FA1C`, with BSS at `$FC00` before the high-stage limit. Z80
  resident `SYSTEM.BIN` loads at `$8400`, ends at `$EB84`, leaves 3195 raw
  bytes before high state at `$F800`, and has 3072 bytes of sector-rounded
  load room.
- Boot smoke testing is documented in `BOOT_SMOKE_TEST.md`, and `make validate`
  performs static memory-map checks before hardware flashing.
- Battery-backed date/time is complete and hardware-validated: the MCP7940N
  runs on the buffered 8255/74LS07 I2C bus, `DATE.COM` displays and sets date and
  24-hour time, and `UTILS/I2C.COM` owns bus/SRAM/phase/MFP diagnostics. FAT
  create, access, and write timestamps now use validated RTC values; missing,
  stopped, invalid, or unreadable clocks retain the deterministic
  `1980-01-01 00:00` fallback.
- The first read-only memory/process-management probe is in place: the OS exposes
  memory info/region vectors and `MEM.COM` reports them.
- Z80 data banking is complete and hardware-validated: the ATF1504AS provides a
  16 KiB `$4000-$7FFF` window, resident APIs own allocation and object lifetime,
  and `BANK LOAD` streams files directly from VERA SD into allocated banks.
  `TYPE @<id>` proves normal app consumption. The manufactured-PCB 6502 has the
  equivalent resident and `BANK.COM` backends and is hardware-validated.
- The first reusable game helper is complete and app-local: resource loading
  streams SD files into cataloged app banks, VERA helpers upload assets and set
  bitmap/sprite state, and input helpers expose retained SNES state. `GAMES/GAME`
  demonstrates the full bitmap/palette/sprite path with SNES port 1 and keyboard
  control without growing `SYSTEM.BIN`.
- Disk/system metadata has a first implementation: `LABEL.COM /v` reports label,
  FAT type, SD addressing mode, cluster size, total bytes, free bytes, and used
  bytes. `DIR.COM` is intentionally kept small and fast; it supports timestamps,
  compact size/`<DIR>` output, wildcards, and `/ad` directory-only listings.
  `LS` aliases to `DIR.COM`.
- Z80 and 6502 VERA SD block reads and writes now use platform-specific assembly
  payload loops behind the portable driver API. The read loop is active in ROM,
  stage zero, `SYSTEM.BIN`, and app-local SD users; the write loop is active in
  `SYSTEM.BIN` and write-capable apps. Z80 hardware testing showed a large boot
  and file-read speedup and a smaller but noticeable copy/write speedup. The
  6502 path builds and validates on the host and still needs hardware timing and
  correctness testing.
- Portability remains the main project goal, but targeted machine-specific
  assembly is acceptable when it stays behind portable C driver or OS APIs and
  materially improves speed, size, or hardware reliability. All public API
  declarations, data, and status contracts remain C; assembly is an internal
  backend only.
- The direct PS/2 polling experiment has been retired from the build. Z80 8255
  polling could see valid scan codes but missed too many frames to become a
  reliable resident console input path. Future keyboard work should use the
  uniform hardware/interface direction in
  `docs/wiring/complete/KEYBOARD_INTERFACE_PLAN.md`.
- The ATtiny861A input adapter lives under `src/firmware/Input/`. It
  supports one PS/2 keyboard, one PS/2 mouse, four SNES controller ports, and a
  CPU-paced latch/clock/data/ready host interface. Z80 hardware validation has
  covered adapter status, translated keyboard characters, controller events, and
  mouse messages through `UTILS\INPUT`. `SYSTEM.BIN` has resident input integration:
  `console_getline()` polls both UART and adapter keyboard-character/navigation
  messages, while the public nonblocking `input_poll` ABI exposes raw adapter
  events to apps,
  draining adapter characters into a small resident queue so raw down/up events
  do not make normal typing overflow the adapter queue.
  `SNES.COM` has been retired; `UTILS\INPUT` now includes the adapter SNES
  controller diagnostic path.

Current flat-memory refactor direction:

- Treat the visible 64 KiB address space as four conceptual 16 KiB regions where
  practical, but do not require every platform to assign the same role to the
  same address range.
- Keep resident code/data high, resident BSS/workspace separate from the resident
  file image, and transient apps in a mostly 16 KiB window.
- Keep banked-memory windows platform-specific behind the common OS data API.
  The validated Z80 contract is a `$4000-$7FFF` 16 KiB window; 6502 hardware can
  use a different decode behind the same service surface.

Near-term feature priorities:

The agreed platform sequence is:

1. Finish using RTC date/time for every FAT create/update timestamp, with the
   deterministic 1980 fallback when the clock is unavailable or invalid.
2. Audit the completed 6502/Z80 OS, app ABI, serialized structures, drivers,
   and build assumptions for portability.
3. Bring up and port the MC68B09P, following
   `docs/wiring/6809_BREADBOARD_BRINGUP.md`.
4. Bring up and port the 8088, following
   `docs/wiring/8088_8086_BREADBOARD_BRINGUP.md`.
5. Return to the 68000 and 8086 after the first 16-bit port has exposed the
   remaining ABI and toolchain issues.

1. Completed: shell line editing provides backspace, left/right cursor movement,
   and four session-only recall entries with up/down draft restoration. It is
   UART-safe and uses the same events for serial CSI arrows and ATtiny arrows.
2. Completed: the uniform ATtiny input transport has been hardware-tested on
   both Z80 and 6502. Keyboard, SNES, and mouse messages use the same resident
   input ABI; do not reintroduce direct PS/2 polling.
3. Promote the app-local game helper from the reference `GAMES/GAME.COM` into
   the baseline for future games. The current demo validates SD-to-banked-RAM-to-
   VERA bitmap/palette/sprite loading and SNES/keyboard control on Z80.
4. Build `EDIT.COM`, a compact DOS-EDIT-inspired full-screen text editor. Start
   with one 8.3 text file, VERA text rendering, keyboard cursor/edit commands,
   session-only dirty-state handling, complete-file save, and a 64 KiB banked
   document limit. Keep it a transient app and use app-local FAT write code so
   it does not grow `SYSTEM.BIN`. Larger documents, multiple buffers, search,
   and DOS-compatible UI details are follow-on work.
5. Add the shared transient-app Ctrl-C control policy documented in
   `docs/CTRL_C_PLAN.md`: Ctrl-C requests a clean abort at defined
   polling/checkpoint locations, while apps remain responsible for restoring
   VERA state and releasing banked objects before returning. Do not attempt
   asynchronous termination from the resident OS.
6. Add an app-linked command-option helper. New or substantially revised apps
   should accept `-h`, `--help`, and `/?`, while retaining existing positional
   syntax for compatibility. Named options should be introduced only where they
   make a command clearer (for example `--path`, `--length`, `--force`), may be
   supplied in any order, and must not require a resident parser or a wholesale
   rewrite of stable utility commands.
7. Completed: the common data-banking API is hardware-validated on both Z80 and
   the manufactured-PCB 6502. Executable overlays and arbitrary program
   placement remain separate loader work, not prerequisites for banked data.
8. Hardware cleanup for ongoing tinkering: new boards and a backplane should
   reduce wiring risk before software starts depending on more signals.
9. Completed: battery-backed RTC. The MCP7940N buffered-I2C hardware, generic
   bit-banged I2C layer, MCP7940N driver, oscillator/battery status handling,
   independent date/time setting, MFP square-wave control, `DATE.COM`, and
   `UTILS/I2C.COM` diagnostics are implemented and hardware-validated. No
   resident periodic interrupt service is needed. Alarm, calibration, and
   power-fail timestamp presentation remain optional extensions.
10. Completed: FAT creation and content-update paths use centralized validated
   MCP7940N-to-FAT date/time packing. New entries receive creation, last-access,
   and write fields; replace/append operations refresh write date/time. Missing,
   unset, stopped, invalid, or unreadable RTC hardware falls back to
   `1980-01-01 00:00` without failing the filesystem operation. Compact
   platform-specific register readers keep this out of the nearly full resident
   system while validation and packing remain shared C.
11. Active next step: perform the portability audit described in the platform
   sequence above before starting the MC68B09P implementation.

Paused filesystem work to resume after memory/layout stabilization:

- Files and paths: nested 8.3 path traversal, broader append/update,
  multi-cluster file creation, `mkdir`/`rmdir`, basic copy, wildcard copy, move,
  wildcard move, wildcard delete, shared resident path resolution for apps, and
  label writing now exist.
- Errors and status: fuller last-error reporting, shared built-in/app error
  formatting, and clearer human-facing error text.
- Disk and system metadata: first free/total space, cluster size, filesystem
  type, SD addressing mode, and label reporting is implemented through
  `LABEL.COM /v`; volume label writing is implemented through `LABEL.COM`.
  Manual media reinitialization exists through the resident `media refresh`
  command. The current VERA SD backend does not provide reliable card-change
  detection, so automatic media-change handling is deferred unless future
  hardware or a backend exposes a clear signal. Directory listings print FAT
  write timestamps; new entries still use fixed placeholders pending the active
  RTC-to-FAT timestamp integration.
- Still deferred: long filenames, automatic media-change detection, random
  in-place file modification, and generic partial
  overwrite/truncate APIs. `EDIT.COM` can initially save by rewriting its whole
  file through app-local write support, so none of those are blockers for the
  first editor.

Immediate memory/layout questions:

- Can the 6502 resident image avoid crossing `$FE00` while FAT and process
  services continue to grow?
- Can stage zero get smaller without depending on inherited VERA SD card state?
  The attempted inherited-state optimization reduced it to about 3100 bytes, but
  failed on hardware with `S0 read $02`.
- Continue measuring resident read/path services separately from app-local FAT
  mutation stacks so future app features do not quietly consume `SYSTEM.BIN`.
- Does the new 6502 VERA SD read/write assembly path provide the expected
  hardware speedup without regressions in boot, file reads, or writes?
- Keep removing platform-specific staging code that can be replaced with
  role-based or platform-neutral boot contracts.
- Should the fixed 6502 OS vector/command-line/cache page remain at `$8000`, or
  should those addresses be moved/abstracted as part of the memory ABI?
- Should memory size reports and map checks become mandatory build output before
  more resident FAT features are added?

## Resident System Growth Options

This section captures the current design options for making an ever-growing
resident system work on all supported systems. The immediate pressure is visible
on 6502, but the goal is a common model that also makes Z80 and future ports
easier to reason about.

### 1. Two-Stage System Load: Chosen Core Solution

Use ROM to hand off through a tiny RAM-resident stage on every supported
platform. The stage may be loaded as a small external file or embedded in ROM and
copied to RAM if a platform needs that. It does only the minimum:

- establish a known-good stack
- reclaim/disable ROM
- install or preserve a minimal handoff state
- load, copy, or relocate the larger resident system into reclaimed RAM
- jump into the real system entry point

This is the chosen long-term fix and should be implemented the same way for both
6502 and Z80. The large system no longer has to fit entirely below `$8000` on
6502 while ROM is still mapped, and the ROM loader's C stack no longer competes
with the final system image. On 6502, the resident system can use `$8000-$FFFF`
only after ROM is disabled, so a small low-memory stage is a natural bridge. On
Z80, the same staged pattern keeps the platform model aligned even though the
current Z80 map has more room.

Tradeoff: this adds a more complex boot contract and either a second system
artifact or a ROM-embedded image section. It should be implemented with
build-time map checks from the start. The current 6502 implementation uses an
SD-loaded `STAGE0.BIN` plus a ROM-prepared sector list.

### 2. Resident Core Plus Transient Commands: Not A Primary Size Strategy

Keep `SYSTEM.BIN` focused on the true resident OS:

- console
- internal block device support needed for resident FAT access
- FAT/file/path primitives shared by apps
- app loader and command dispatch
- OS/BDOS vectors
- memory manager

This remains a useful boundary for large optional tools, but it is not the main
strategy for solving resident-system growth. CP/M and DOS both kept certain command
behavior resident, and JRE8BOS may eventually move some small/common commands
back into the resident system for ergonomics and compatibility of expectations.
The system should not depend on pushing every user-visible command out to `.COM`
files just to make the resident image fit.

Tradeoff: many FAT services still need to stay resident so apps can share them.
Moving command UI out is neither enough by itself nor always desirable.

Current trimming checkpoint: LCD and LED drivers have moved into `LCD.COM` and
`LED.COM`; raw block diagnostics have moved into `SD.COM`; register dump and
memory dump formatting are local to `DEBUG.COM`, `HEXDUMP.COM`, and `BANK.COM`.
Resident builds also gate out platform register dumps, unused VERA color/border
wrappers, and the old `fat_read_file` compatibility wrapper. The resident system
still carries VERA SD and core VERA text support because FAT access and console
output depend on them. After trimming unused direct FAT app vectors, making
debug output opt-in, moving resident 32-bit decimal formatting out to `DIR.COM`,
moving all FAT mutation paths into their relevant `.COM` apps, moving verbose
media reporting to `LABEL.COM /v`, and adding the resident ATtiny
input-adapter/editor path, current size is measured by the build reports.

#### Current Feature Measurements

The `BANK.COM` raw mapping/direct-load split saved 275 bytes in the Z80 resident
image and restored a full 512-byte sector-rounded load margin. The allocator's
object-ownership lookup now uses a bitmap rather than scanning the catalog.

The next substantial optional resident reduction is the FAT file-write suite.
The Z80 link map places its VERA SD write, block write, FAT write-common,
file-replace, and zero-length-create code across roughly 5 KiB of resident code.
The number is an approximate span, not an exact independently removable total:
the routines share FAT read/path helpers with the core filesystem.

The append operation has moved to `ECHO.COM`; resident `TOUCH.COM` retains only
the narrow zero-length create operation it needs. Keep the remaining resident
write support only where another resident feature requires it. VERA text, SD
reads, FAT read/path traversal, app loading, console/input, and banking
allocation/object access remain resident-core functionality.

#### OS Bank Workspace Plan

Status: data banking is complete; phase 1a is the selected OS-bank integration.
The boot/mount sector resides at
`$4000-$41FF` in OS bank `$04` and is mapped only during `fat_init`; this never
overlaps an app payload or a `BANK LOAD` destination. The active FAT work sector
remains flat. The earlier attempt to move both buffers showed that the
single bank window cannot simultaneously hold OS workspace and an app payload
in `$4000-$7FFF`. A first C transfer-bridge prototype that restarted FAT
traversal per 512-byte chunk was measured and removed: it cost 256 bytes in Z80
`SYSTEM.BIN`, 67 bytes in `BANK.COM`, and regressed large `BANK LOAD` reads.
The resident-only sequential C version also exceeded the resident limit at
30,055 bytes (359 bytes beyond the rounded limit), so it too was removed. The
first full C mapper-routing attempt moved `fat_buffer` to `$4200`, grew Z80 to
29,582 bytes, and produced corrupted transient output during `DIR.COM` hardware
testing; it was removed. Further workspace relocation is optional filesystem
performance work, not a prerequisite for the validated allocator, object, and
direct file-to-bank loader contract. It must preserve the existing
sequential/direct VERA-to-bank read speed and be introduced as a smaller,
independently testable backend. The 6502 keeps flat storage until its memory
CPLD is wired.

ABI `0x0028` moves safe direct file-to-app-bank loading into the resident OS as
the C `mem_bank_file_read` vector. `BANK.COM` no longer selects the mapper for
file reads; the OS validates the app-bank range and restores flat mode. This
costs 172 bytes in Z80 `SYSTEM.BIN` (leaving 419 raw bytes but no sector-rounded
margin) and 200 bytes in the 6502 image, while reducing Z80 `BANK.COM` by 109
bytes. It preserves the existing direct VERA SD payload transfer. Any Z80
assembly used below this vector remains a private backend; 6502 uses the same C
surface and currently returns unsupported until banking hardware is present.

ABI `0x0029` removes resident append-file support. ABI `0x002A` then removes
resident replacement-file support, and ABI `0x002B` removes the final resident
file-creation vector. `ECHO.COM` links both redirection paths and `TOUCH.COM`
links zero-length creation, preserving command behavior while moving all FAT
mutation paths to SD-loaded application code.

Potential future filesystem workspace layout: OS bank `$04` can hold related
data in one bank so a resident filesystem operation can map it once, use its
sector buffers and staging storage together, then restore flat mode before
returning to a transient app:

```text
$4000-$41FF  boot/mount sector                 512 bytes
$4200-$43FF  active FAT work sector            512 bytes
$4400-$45FF  FAT-sector cache                  512 bytes
$4600-$47FF  directory-sector cache            512 bytes
$4800-$7DFF  file-operation staging buffer  13,824 bytes
$7E00-$7FFF  workspace header, version, flags  512 bytes
```

Optional future phases:

1. Complete phase 1a: move `boot_sector` behind the internal mount-workspace
   API. The Z80 uses OS bank `$04`; 6502 retains its flat array.
2. Completed first slice: add the C `mem_bank_file_read` vector. It keeps
   direct VERA-to-app-bank reads inside the OS and makes the mapper lifetime
   explicit without exposing a raw mapper API to apps.
3. Add internal mapper choreography before moving `fat_buffer`:
   - app-bank reads: map the target bank for SD data sectors, map OS workspace
     only for FAT metadata, then restore flat mode;
   - flat reads: map OS workspace for FAT metadata and flat RAM for each data
     sector, so transient BSS at `$7800-$7FFF` remains usable;
   - resident writes: copy app input into a flat staging sector before mapping
     OS workspace for FAT updates and SD writes. `ECHO.COM` is the first case
     because its source buffer is in transient BSS inside the bank window.
   The C API stays unchanged. A Z80 assembly transfer backend is allowed only
   behind these routes when the measured C implementation cannot fit or retain
   direct-transfer speed; 6502 starts with its C backend when wired.
4. Add tagged FAT and directory sector caches, invalidate them on `media refresh`
   and relevant writes, and measure actual SD-read reductions on hardware.
5. Add internal sequential read/write helpers that use the 13.5 KiB staging
   region for copy, archive, and future large metadata work. Keep `BANK LOAD` on
   its existing direct VERA-to-app-bank path because staging would add a copy.

Banks `$05-$07` remain reserved for future OS use. Do not allocate a second
workspace bank until a measured workload needs double buffering, a larger staging
area, or a separate cache.

### 3. Loadable OS Modules Or Overlays: Revisit Carefully

Do not pursue a split such as separate `FATWR.BIN`, `PATHS.BIN`, or `META.BIN`
modules for the current core filesystem path right now. That model adds too much
ownership and call-path complexity, and it splits closely related filesystem logic
in a way that is not a good fit while the boot contract and flat memory map are
still settling.

However, the app-local driver trim is a useful data point: moving narrow hardware
and diagnostic code to the commands that use it saved resident space without
weakening the shared API. A future overlay/module design may be worth revisiting
if it is broad and explicit, not an ad hoc split of FAT internals.

Possible future overlay candidates:

- optional console backends or terminal features
- non-critical disk metadata/reporting helpers
- compatibility shims
- larger copy/move tools that need temporary buffers or banked workspace
- rarely used filesystem maintenance tools

Rules before revisiting:

- the resident kernel must still boot, load apps, and access files without loading
  an overlay
- core FAT read/write/path correctness should not depend on a chain of optional
  modules
- overlays need a stable load address, ownership model, error convention, and
  version check
- banked RAM should exist first if overlays are expected to relieve meaningful
  pressure instead of merely moving bytes around inside the same 64 KiB map

### 4. Banked RAM: Current Data Layer And Later Growth Path

Use the extra 512 KiB SRAM for banked buffers, overlays, caches, or larger
programs. Banked RAM can eventually hold:

- filesystem buffers or caches
- optional OS modules
- copy/move staging buffers
- larger applications
- memory test/diagnostic regions

The first data-banking layer is now complete on Z80: allocation, safe ownership,
direct file loading, object reads, and hardware diagnostics are resident OS
services. It is deliberately for data, not code execution. The remaining 6502
task is hardware validation of that same API.

`UTILS/VERA.COM` now validates the first resource-facing use of that layer:
`BANK LOAD <file>` streams disk data into an allocated catalog object, then
`VERA RESOURCE UPLOAD <id> <vram-address>` copies that object to VRAM through
the bounded object-read ABI. This is the intended pattern for graphics, sprite,
audio, and other game assets. A future game should own the same lifecycle through
the public APIs, rather than map raw banks or rely on `BANK.COM` diagnostics.

Near-term banked-RAM design notes:

- keep the first visible bank window common in concept, even if the GAL/hardware
  decode differs by CPU
- keep the current JRE6502 and JREZ80 GALs as address/control decoders; do not
  pack the full bank register into them
- use one ATF1504AS-class memory CPLD for bank state and 16 KiB window address
  selection; the Z80 GAL can probably provide a spare I/O write strobe, while
  the 6502 board likely needs separate memory-management decode unless an
  existing device select is removed
- hide bank select behind OS calls so apps do not know which latch or I/O address
  a board uses
- use `BANK.COM` as the hardware validation app before making a new platform
  depend on banks; its Z80 `$4000`/16 KiB constants describe the validated board
- prefer banked RAM first for data buffers and diagnostics; executable overlays
  can come later after load/entry ownership is clearer
- document fixed RAM versus banked RAM in the memory map before exposing APIs

Tradeoff: current hardware still needs a clean bank-select path, and banked memory
is not directly executable unless the selected window is mapped into the CPU's
visible address space.

### 5. Compiler And Code-Size Optimization: Early Prerequisite

The recent FAT write work plausibly added several kilobytes, especially on 6502 C.
It introduced cluster allocation, FAT updates, directory entry mutation, directory
cluster initialization, delete/free-chain behavior, rename, sector writes, status
handling, and more 16/32-bit arithmetic. cc65 can pull in helper routines quickly
for those patterns.

Possible size work:

- make debug/trace builds opt-in for release images through `DEBUGOUTPUT=1`
- add `make size` or `make report`, and make the size checks run as part of the
  normal build rather than as a separate optional make stage
- compare compiler optimization flags per platform before starting the staged
  loader work, especially cc65 and z88dk size-oriented flags
- add compilation gates so ROM, stage-1, resident system, app, and SD artifacts
  are always checked/refreshed together
- audit 32-bit arithmetic in FAT paths
- replace generic C helpers with smaller specialized routines where it matters
- remove duplicate status/string tables from resident code where possible
- keep FAT write operations split by responsibility so resident builds only link
  broadly useful read/path/create/replace/append code, while less common
  mutations remain app-local
- keep narrow hardware support in apps unless most of the resident system or app
  ecosystem needs it
- use narrow platform assembly fast paths for measured hot loops while keeping
  the portable C driver/API as the behavioral contract

Compiler flags, size reports, and build gates should be addressed before or at
the very beginning of option 1. Deeper code refactors can come later.
Architecture changes are still expected to buy much more room than flags alone.
Current flag notes: cc65 `-O` and `-Os` produce the same 6502 resident-system
size for the current source. cc65 `-Cl` is not a good default here; it overflowed the
6502 system RAM area by 219 bytes. z88dk `--opt-code-size` is now enabled with
`-SO3` and reduced the Z80 resident system by about 1.2 KiB.

Current performance notes: benchmark instrumentation exists in `BENCH.COM`.
Exact power-of-two FAT/block arithmetic has been changed to shifts/masks where it
was simple and safe. Z80 and 6502 VERA SD now use assembly payload loops for
block reads and writes behind the shared driver API. Z80 has been validated on
hardware; 6502 should be measured with the same benchmark/copy workloads before
and after copying the new artifacts.

Current size checkpoint after moving narrow services to apps, aligning Z80 stage
zero, removing stage diagnostics, replacing resident decimal division, moving
Z80 stage zero up to `$E700`, allowing Z80 `SYSTEM.BIN` to overlap old stage-zero
memory through a low-RAM tail-copy trampoline, pruning unused app-facing OS ABI
entries, making debug output opt-in, moving resident 32-bit decimal formatting
out of the OS, moving path helpers and create/replace/append into the resident
ABI, moving verbose media reporting to `LABEL.COM /v`, and adding Z80/6502
assembly payload loops for VERA SD reads/writes:

- 6502 `SYSTEM.BIN`: 28387 bytes, `$8100-$EFE2`, 3613 bytes free before `$FE00`
- 6502 `STAGE0.BIN`: 5065 bytes, `$1000-$23C8`
- Z80 `SYSTEM.BIN`: 26615 bytes, `$8400-$EBF6`, 3072 bytes of sector-rounded
  free load room and 3081 bytes of raw free space before `$F800`
- Z80 `STAGE0.BIN`: 4893 bytes, `$E700-$FA1C`

### 6. Memory Map Changes: First Implementation Step

Revisit the flat 64 KiB map after ROM reclaim. A likely 6502 target shape is:

- low RAM: zero page, CPU stack, small kernel workspace, and possibly stage-1
  loader state
- mid RAM: transient app area or movable free RAM
- high RAM after ROM disable: resident system body, OS vectors, system buffers,
  and high BSS

The current fixed 6502 OS vector/command-line/cache addresses at `$8000+` are
convenient after ROM reclaim, but awkward while ROM is still mapped. A staged
loader could preserve those addresses while still allowing the real resident body
to live above `$8000`.

The 6502 memory-mapped I/O should be evaluated first. Moving MMIO down into low
RAM, possibly just above zero page and the CPU stack, could reduce GAL complexity
and free pins needed for memory banking. If successful, almost all of
`$8000-$FFFF` can become reclaimed RAM, with only CPU vectors at the top needing
explicit handling. That shape also pairs well with a two-stage loader and later
banked RAM.

The candidate low-I/O map is documented in
`docs/wiring/complete/6502_LOW_IO_MEMORY_PLAN.md`, with an inactive GAL candidate at
the current GAL decode notes. Do not move the 6502 I/O page until the staged
loader and 6502 linker maps are updated, because the current ROM loader still
uses RAM starting at `$0200`.

Tradeoff: changing addresses touches hardware decode, platform headers, the ABI,
and apps, so this should be done deliberately and with an ABI bump. The benefit is
large: a cleaner high-memory resident region and fewer GAL constraints for future
banking.

### Recommended Direction

Recommended order after staged-boot hardware testing:

1. Completed: validate 6502 and Z80 staged boot on hardware.
2. Remove remaining staging special cases that can become role-based now that both
   platforms have stage zero, sector-list handoff, ROM reclaim, and
   resident-system entry.
3. Do the early parts of option 5 continuously: keep always-run size/map reports,
   build gates, and compiler size flags active for both platforms.
4. Revisit option 3 only as a deliberate overlay/module design, not as a quick
   filesystem split.
5. Add banked RAM APIs and diagnostics after the flat post-ROM-reclaim model is
   reliable on both platforms.
6. Resume paused FAT files/paths, errors/status, and disk metadata work once the
   staged boot contract is common.

The guiding rule: first make the boot contract common, then remove platform-only
staging branches, keep binary sizes visible and gated, and only then depend on
banked memory or overlays as growth tools.

## Memory Banking And ROM Removal

Current state:
- 6502 and Z80 stage zero both reclaim the boot ROM address space during startup.
- The 6502 memory map is currently under pressure: the loaded system image is
  close enough to `$8000` that both the ROM loader's C stack and the system's own
  early C stack need an explicit, verified home.
- Both current systems have 512 KiB SRAM installed. Z80 uses it through the
  validated 16 KiB bank window; 6502 currently uses only the CPU-visible 64 KiB
  until its CPLD wiring is built.
- VERA SD is the current block backend; GPIO SD/SPI is no longer part of ROM or
  system builds.
- `BANK.COM` is the validated Z80 banking diagnostic and direct file-to-bank
  loader. It owns raw mapping tests, while the resident OS owns allocation,
  object lifetime, and object reads. The same command builds on 6502 but reports
  that its backend is unsupported.

Todo:
- Keep the validated 6502 and Z80 `STAGE0.BIN` plus sector-list `SYSTEM.BIN`
  load/entry model stable while trimming resident size.
- Z80 stage zero now buffers resident sectors that overlap active stage-zero code
  and copies that tail from a low-RAM trampoline, so resident growth is limited by
  high runtime state at `$F800`, not by the old `$E700` stage-zero location.
- Build-time checks cover the 6502 ROM loader BSS end, loader stack boundary,
  resident-system load range, stage-zero runtime overlap with the rounded
  resident sector load, OS vector page, and high-BSS use.
- 6502 stage zero now buffers a partial final resident sector so sector-rounded
  SD reads cannot write through the `$FE00-$FEFF` I/O page.
- Current build validation checks the ROM RAM/BSS/data end against the
  stage-zero load/ROM stack address and requires at least 1024 bytes of margin.
- Decide whether the 6502 system startup should disable ROM in assembly before
  calling C, allowing the system C stack and resident high memory state to move
  above `$8000`.
- Keep stage zero tiny by passing it prepared boot metadata from ROM instead of
  linking FAT parsing into it.
- 6502 ordinary resident BSS is in fixed low RAM at `$0200-$0FFF`; filesystem
  workspace and bank-transfer state use `$2600-$2CFF`. Both stay outside the
  `$4000-$7FFF` bank window and transient app code.
- Completed on Z80: add RAM bank switching for the extra SRAM address lines.
- 6502 CPLD/GAL software support is complete; run the full `BANK TEST`, object,
  and file-loading checks on the wired machine to re-validate it.
- Define a bank-select hardware path. Current decision for the wired JRE6502 and
  JREZ80 prototypes: use the active GALs for decode/strobe generation only, and
  put bank state plus 16 KiB window selection in one ATF1504AS-class
  memory-management CPLD if possible. The current plan is documented in
  `docs/wiring/complete/MEMORY_BANKING_GAL_PLAN.md`.
- Keep new board/backplane work in view. Cleaner CPU, memory, I/O, and backplane
  boards may be the practical prerequisite for reliable bank select, keyboard, and
  controller wiring.
- Turn the current startup-time ROM disable path into a documented memory-control
  service.
- Add memory management so programs can load to arbitrary addresses and support larger/arbitrary sizes.

Recommended next milestone:
1. Completed: validate and document the 6502 stage-zero/sector-list load/entry
   model so large system images boot reliably.
2. Completed: validate Z80's stage-zero/sector-list `SYSTEM.BIN` model on hardware.
3. Remove any remaining staging code paths that only existed because 6502 and Z80
   booted differently.
4. Define the memory-control ABI and data model without changing app loading yet.
5. Add platform hooks for querying total RAM, fixed RAM, banked window size, and
   current bank state.
6. Pick one common first banked window shape for both platforms, then expose
   platform-specific details behind OS calls.
7. Enable the diagnostic command/app backend so it can select banks, fill/test
   banked RAM, and copy data between fixed RAM and a banked window.
8. Only after the bank hardware and diagnostics are stable, teach the transient
   loader about larger or bank-assisted programs.

Implementation thoughts:
- Define a platform memory-control API in the OS table first. Keep it small: query memory layout, select RAM bank, map/unmap ROM, and copy between banks.
- Make ROM responsible only for loading `STAGE0.BIN`, preparing the `SYSTEM.BIN`
  sector list, installing boot-service entry points somewhere stable, and handing
  off. If ROM can be unmapped, entry stubs must live in RAM or in a small
  non-switched page.
- Reserve a fixed low or high RAM page for:
  - boot-services/OS call gates
  - current bank state
  - interrupt/vector trampolines
  - transient command line/cache metadata
- Teach the resident system to maintain a memory map with regions such as
  resident system, transient program, file buffers, banked buffers, and free RAM.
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
- Which physical ATF1504AS package and pinout should be used for the first
  memory-management CPLD?
- The first shared target is a 16 KiB banked RAM window, with platform-specific
  decode hidden behind the same command/API surface. The actual address window
  may differ between platforms.
- Do 6502 and Z80 expose compatible bank units, or should the OS present a portable abstraction over platform-specific sizes?
- Should apps be CP/M-style fixed `.COM` images first, with a later extended executable format for arbitrary placement?

## Console/Input/Output Routing

Todo:
- Completed: console input is mirrored from the serial UART and the uniform
  ATtiny adapter keyboard path. Direct CPU-side PS/2 polling remains retired.
- Completed: shell input supports backspace, left/right cursor movement, and
  four in-RAM up/down command-recall entries. The VERA editor cursor is a static
  underline sprite which overlays, rather than replaces, the character beneath
  it. SD persistence and Home/End/Delete remain deliberately deferred.
- Keep normal console output mirrored to serial and VERA. Apps use the OS
  console API and do not choose a target device.
- Optional later work: probe boot-time devices and report what was found.

Implementation thoughts:
- Keep the console router as the single policy boundary: UART and adapter feed
  one input event path, while `console_putc` mirrors to UART and VERA text.
- Do not add console selection/status vectors while mirrored I/O is the intended
  product behavior; this preserves resident space and keeps apps device-agnostic.
- `UTILS\VERA` may use direct VERA calls for graphics diagnostics only; it is not
  a normal console-output route.
- Keep command recall modest, such as 8 or 16 entries, and measure resident size
  before increasing history depth.
- Current behavior: `SYSTEM.BIN` mirrors normal console output to serial and
  VERA, and accepts both UART and adapter keyboard input.
- Keep ROM and `SYSTEM.BIN` console behavior aligned where their smaller ROM
  feature set permits it.
- LCD detection likely needs either a safe HD44780 busy/status read with timeout or a platform capability override for write-only wiring.
- Keyboard input should enter through a small transport with buffering/status,
  not through CPU-speed-sensitive PS/2 bit polling in the resident console loop.
- VERA text output should be treated as a console backend, not only an app feature. The current VERA driver already has enough primitives for putc, clear, color, border, and cursor movement.
- VERA can start as a direct character backend. Add a text buffer only if we need redraw, scrollback, richer terminal behavior, or output replay after switching routes.

Questions to settle:
- Should input be single-source only, or should UART and keyboard both feed a shared input queue?
- Do we want ANSI escape handling in the VERA backend, or should shell/apps use explicit OS calls for color/cursor?

## VERA Hardware Commands

Current first pass:
- `VERA.COM` now has an app-local diagnostic/demo surface for text, color,
  palette, raw VRAM, sprites, and PSG sound.
- Text and console-adjacent commands: `clear`, `echo`, `goto`, `status`,
  `border`, display `window`, `color`, `text`, `bars`, and `charset`.
- Raw hardware commands: `bitmap bars`, `bitmap checker`, `tile demo`,
  `tile scroll`, `restore`, `load`, `bitmap show`, `vram poke`, `vram fill`,
  `vram dump`, `palette set`, `palette bars`, `palette load`, `sprite show`,
  `sprite move`, `sprite hide`, `sprite bounce`, `psg tone`, `psg noise`, and
  `psg stop`.
- Keep VERA text-console support separate from richer VERA hardware tests. The
  console path should stay small and reliable, while `VERA.COM` and later demo
  apps can carry larger graphics/sound helpers locally.

Future work:
- Add deeper tile-mode tests, including external tile assets and more realistic
  map scrolling, after the procedural tile demo is validated on hardware.
- External asset loading is available through generic VRAM `load`, `palette
  load`, `bitmap show`, and optional sprite image addresses. Add higher-level
  wrappers for complete tile/sprite asset bundles only after the raw loaders are
  validated with real files.
- Generic `VERA.COM load` is functionally useful but too slow for game-style
  asset streaming. Revisit with platform-specific SD-to-VERA loaders that read
  raw sectors or file clusters and stream them into VERA DATA0 using tight
  6502/Z80 loops, avoiding the current generic file-read-buffer-then-register
  write path where possible.
- Measure any future fast asset loader against the current generic path with
  machine-reported timing, not human stopwatch testing. Useful tests include
  loading a fixed 38,400-byte bitmap to VRAM, loading a palette, and streaming a
  known number of raw sectors to VRAM without changing display mode.
- Grow the sprite/audio tests into small standard demos where useful: bouncing
  sprite, raster/color bars, simple waveform/noise tests, and maybe a tiny game
  input visualizer once controller polling exists.
- The boot-services and OS tables already expose `vera_set_color` and `vera_set_border`. If `vera_set_color` currently only preserves or forces part of the color byte, update the VERA text driver to make foreground/background explicit.
- Use numeric parsing already exposed through OS vectors, and accept both hex and small decimal where useful.
- Consider a shared color parser later if LCD/console/VERA all start needing color-like arguments.
- Keep these richer VERA features out of `SYSTEM.BIN` unless several apps or the
  console path genuinely need them. `VERA.COM` and later demos/games can carry
  larger graphics/sound helpers locally.

Questions to settle:
- Do we want color names (`red`, `cyan`, `white`) or only numeric values?
- Should `VERA.COM` change the current console output color if VERA is selected as the console backend, or only the VERA device state?
- How much of VERA graphics/sprite/sound should be a diagnostic command surface
  versus a reusable app/game library?

## Game Controller Input

Todo:
- Provide a portable controller API that can report raw button state and controller presence.
- The resident `input_poll` ABI now exposes controller state alongside keyboard
  and mouse adapter events; keep higher-level game policy app-local.

Implementation thoughts:
- Use the existing `snes.s` reference as the hardware template:
  - latch the controller state
  - clock out three bytes per controller
  - read active-low data lines for up to two controllers
- Preserve the useful byte layout from the reference:
  - byte 0: `B/Y/Select/Start/Up/Down/Left/Right`
  - byte 1: `A/X/L/R` plus constant high bits for SNES detection
  - byte 2: presence marker, with `$00` meaning present and `$FF` meaning absent
- The direct polling implementation existed as `SNES.COM`, using a shared C
  driver with platform callbacks for latch, clock, and data. It was useful for
  wiring bring-up but has been retired from normal builds.
- Current controller diagnostics are through `UTILS\INPUT` and the ATtiny input
  adapter. `utils\input snes [count]` prints SNES state-change messages with button
  names for either controller port.

Questions to settle:
- After the polling app works, should controller state be exposed through OS
  vectors, a shared input abstraction, or remain app-local until a game needs it?
- Does ROM need any controller diagnostic hook, or is this strictly a system/app
  feature?

## CP/M And DOS Alignment

Direction:
- JRE8BOS is not trying to become binary-compatible with CP/M or DOS.
- The programming model should remain JRE8BOS-native: apps are built against the
  JRE8BOS OS/BDOS-style ABI and can be recompiled from source for each supported
  CPU.
- CP/M and DOS are references for useful conventions, command behavior, filesystem
  shape, and user expectations.
- A future compatibility loader or shim for selected CP/M/DOS programs may be
  explored later, but it is explicitly low priority and should not distort the
  native ABI or short-term app model.
- Do not add DOS PSP, DOS `INT 21h`, CP/M FCB binary compatibility, or segmented
  DOS process assumptions unless a future compatibility layer is intentionally
  designed.

Current state:
- Built-in command names, transient `.COM` lookup, and FAT filename lookup are
  case-insensitive.
- The system accepts `A:` as the current drive prefix for built-in file commands and
  transient command lookup. Additional drives are not implemented yet.
- External transient commands remain simple fixed-address `.COM` images.
- Apps have a minimal read-only handle API through the OS vector table, proven by
  `TYPE.COM`, `LOAD.COM`, and `HEXDUMP.COM`.
- Apps can query file metadata and enumerate the root directory or nested 8.3
  FAT subdirectories through OS vectors, proven by `DIR.COM`, `LABEL.COM`, and
  `HEXDUMP.COM`.
- FAT filename support is intentionally limited to 8.3 names for now. Long
  filename entries are not created, and LFN support is out of scope until the
  core filesystem and memory-management work have more room.
- File reads now support root files, nested 8.3 paths, and a current-directory
  model shared by built-ins and apps.
- The resident OS now exposes path resolution and separator testing through ABI
  `0x0016`, so read apps and write-capable apps share current-directory and `A:`
  drive handling without duplicating that resolver in every command.
- The resident OS still exposes a cache invalidation hook for FAT/media metadata.
  The verbose media-info query itself is now app-local to `LABEL.COM /v`.
- `DIR.COM` supports shared, case-insensitive `*` and `?` wildcard matching
  against displayed 8.3 names, `/ad` directory-only filtering, and compact
  timestamp/size output. The shell aliases `LS` to `DIR.COM` and `CAT` to
  `TYPE.COM` before same-name transient lookup, avoiding duplicate transient
  binaries for equivalent behavior and ignoring stale `LS.COM`/`CAT.COM` files.
- `LABEL.COM /v` reports FAT media metadata: volume label, FAT type, SD
  addressing mode, cluster size, total bytes, free bytes, and used bytes. Keeping
  this out of `DIR.COM` preserves fast load time for the common directory command.
- File metadata now carries FAT attributes through the OS API. `DIR.COM` no
  longer prints the `RHSDA` column by default, keeping the common listing compact.
- The block layer and FAT layer have initial single-sector write support, proven
  through conservative `TOUCH.COM` support that creates zero-byte 8.3 files in
  root, the current directory, or nested subdirectories. Write-capable apps
  link the narrow FAT write module they need locally.
- File deletion exists through `DEL.COM`; it removes normal files and frees their
  FAT cluster chains while refusing directories and read-only/hidden/system files.
  Wildcard deletion exists for matching files.
- In-place rename exists through `REN.COM` for root/current or nested directory
  entries.
- File copy exists through `COPY.COM`. It copies normal files to new destination
  files and refuses overwrite. Wildcard copy exists for copying matching files
  into an existing destination directory. `/y` explicitly allows replacing normal
  destination files.
- File move exists through `MOVE.COM`. File moves are copy-to-new-destination
  followed by delete-source, including wildcard moves into an existing directory.
  `/y` explicitly allows replacing normal destination files.
- Create/update-with-data support exists through `ECHO.COM`. It creates or
  replaces 8.3 text files with `>`, and appends with `>>`.
- Volume label writing exists through `LABEL.COM <name>`.
- Directory creation and removal exists through `MKDIR.COM` and `RMDIR.COM`.
  These commands create or remove one empty 8.3 directory at a time under an
  existing root/current/nested parent. Subdirectories can grow by linking another
  cluster when full; the FAT16 root directory remains fixed-size.
- Attribute display/update exists through `ATTRIB.COM` for read-only, hidden,
  system, and archive bits.
- `FORMAT.COM` has been removed from normal builds. With only one boot drive, a
  runnable formatter would mostly erase the SD card the system is executing from.
  Keep the useful lower-level work as media/FAT primitives instead: trusted block
  capacity reporting, boot-sector generation, FAT/root/data-region
  initialization, and media refresh/identity handling.
- FAT timestamps are displayed by `DIR.COM`. New entries currently use the fixed
  placeholder timestamp `1980-01-01 00:00`; replacing it with validated RTC time
  plus the same fallback is the active next filesystem task.
- Duplicate create/rename targets now use a distinct `exists` status instead of
  the generic `format` status.
- Removing a non-empty directory reports `notempty`.
- User-facing numeric arguments now share the same convention across ROM, system,
  and apps: bare numbers are decimal, while `$` introduces hexadecimal.
- Transient apps can set a return code through `app_exit(code)`, and the shell can
  report the last code with `status`.

Todo:
- Keep aligning user-visible behavior with the best parts of CP/M and DOS while
  preserving a native, portable JRE8BOS app ABI.
- Treat compatibility concepts as inspiration unless they clearly improve the
  native system.

Implementation thoughts:
- Current `.COM` transient apps already resemble CP/M-style command programs. Make that contract explicit:
  - fixed transient load address for classic `.COM`
  - command line buffer provided by OS
  - BDOS-like calls for console, file, and process services
  - return/exit convention
- Keep the boot-services/BDOS distinction:
  - ROM boot services: platform hardware needed for boot and diagnostics
  - BDOS/OS: files, console routing, process loading, command execution, memory services
- Add a small native transient metadata block if useful. It can borrow ideas from a
  DOS PSP or CP/M command tail without being binary-compatible with either system.
  Candidate fields include command line, default drive, current directory, return
  code, last error, and file handles.
- Prefer a native handle-based file API in the OS vector table. CP/M-like FCB
  wrappers can be added later for source-level convenience if they help small apps,
  but binary FCB compatibility is not a goal.
- Normalize command behavior:
  - `DIR`, `TYPE`, `LOAD`, `DEBUG RUN`, external `.COM` commands
  - error text and return codes
  - drive prefix model, even if only `A:` exists initially
- Preserve simple `.COM` apps for small systems, then add an extended executable format for arbitrary load addresses once memory management exists.
- Long-term compatibility experiments, if any, should live above the native OS
  model as optional loaders, translators, or shims.

Possible next milestones:

1. Files and paths:
   - Completed first shared pass: app-visible path resolution for `A:`, `/`,
     `\`, `.`, and `..` is resident behind ABI `0x0016`.
   - Completed deeper 8.3 path traversal for file opens, directory enumeration,
     and app-local write commands.
   - Keep filename support 8.3-only for now; do not implement long filename
     creation or lookup until it is intentionally prioritized.
   - Reuse wildcard matching in future file-management commands where it is
     conservative and non-recursive.
   - Use FAT attributes for filtering and write-safety decisions in future file
     management commands.
   - Extend data-writing beyond command-local text writes into broader
     update/edit behavior.
2. Errors and status:
   - Expand the current return-code support into a fuller last-error convention with
     named error source, numeric code, and optional text.
   - Keep error formatting shared between built-ins and apps.
   - Decide which errors should be user text and which should stay compact status
     identifiers.
3. Disk and system metadata:
   - Completed first reporting pass: free space, total space, cluster size,
     filesystem type, SD addressing mode, and current volume label are displayed
     by `LABEL.COM /v`.
   - Completed first cache/reinit pass: write apps invalidate cached media state,
     and `media refresh` manually reparses FAT state after SD card swaps.
   - Keep media-change handling manual on current VERA SD hardware. Revisit
     automatic detection only if future hardware/backend support provides a
     reliable signal or a cheap probe.
   - Add reusable media-initialization primitives only when a safe non-boot
     target exists: trusted block capacity reporting, FAT boot-sector creation,
     FAT/root/data-region initialization, and media identity checks.
   - The RTC/date-time milestone is complete. Next, add a shared RTC-to-FAT
     timestamp provider with the existing 1980 fallback, then route every create,
     replace, append, copy, move, touch, and directory mutation path through it.
   - Design a native file-handle API after deeper path traversal and the current
     app-local write commands settle. Handles may shrink large write apps by
     moving common open/read/write/close state into the resident OS, but they
     will also grow `SYSTEM.BIN`, so measure before making the write path
     resident.
Active next milestone:

4. RTC-backed FAT write timestamps:
   - Add one shared provider that reads and validates MCP7940N date/time and
     packs the FAT date/time fields, including FAT's two-second resolution.
   - Keep `1980-01-01 00:00` as the nonfatal fallback for absent, unset, stopped,
     invalid, or unreadable RTC state.
   - Route all entry-creation and modification paths through the provider rather
     than duplicating RTC access in each command.
   - Verify create, replace, append, touch, copy, move, directory creation, label,
     and any metadata-update paths that intentionally change write timestamps.
   - Confirm with `DIR.COM` and test across a main-power cycle with VBAT retaining
     the clock.

5. Memory and process management:
   - Keep the validated stage-zero contract common across 6502 and Z80.
   - Add map/size guardrails so future resident growth fails at build time with
     actionable memory-range errors instead of freezing on hardware.
   - Completed first pass: `make validate` checks current static memory-map
     hazards, and `MEM.COM` reports the OS memory map through read-only OS
     vectors.
   - Add a tiny executable header for non-`.COM` programs.
   - Add memory layout query APIs and, later, allocation APIs.
   - Completed on Z80: data-banking APIs, allocation/object lifetime, direct
     `BANK LOAD`, and diagnostic verification. Keep fixed `.COM` loading; banked
     RAM is data storage, not executable program memory.
   - Completed on 6502: the manufactured PCB, shared data-banking API,
     bounce-buffered resident transfers, and `BANK.COM` diagnostics are wired
     and validated.
   - Treat the phased OS-bank filesystem workspace as optional follow-on work
     only when a measured filesystem workload needs it.
   - Add larger/arbitrary program loading only after memory metadata is stable.
6. Console and terminal:
   - Add explicit console routing/status APIs.
   - Select and prototype a uniform keyboard transport. The retired Z80 8255
     PS/2 polling path is documented as a negative result, not the normal path
     forward.
   - Completed Z80 validation: the ATtiny861A adapter carries one PS/2 keyboard,
     one PS/2 mouse, and four SNES ports through `UTILS\INPUT`.
   - First resident integration exists: the host read path is linked into
   `SYSTEM.BIN`, and translated keyboard character messages feed
     `console_getline()` alongside UART input through a small resident queue.
     Navigation events provide left/right editing and four-entry session recall.
     ABI `0x002C` appends the nonblocking `input_poll` app/game event API.
   - Decide whether to support ANSI/VT escape handling or a smaller native terminal
     control API.
7. Shell behavior:
   - Completed first pass: bare commands search the current directory, then the
     fixed `OS/` and `UTILS/` paths. Explicit paths bypass the search list.
   - Skip batch/submission files for now. They are useful eventually, but below
     shell editing, keyboard input, controller testing, and memory banking.
   - Add shell-level redirection after write APIs and handle-style file services
     exist. `ECHO.COM` currently implements its own DOS-like `>` syntax as the
     first write-path probe.
   - Skip pipes for now; reconsider only after process and stream abstractions
     exist.
8. Game/controller input:
   - Completed first pass: direct `SNES.COM` polling test app validated basic
     wiring and has now been retired from normal builds.
   - Current adapter diagnostic: `UTILS\INPUT` reads 32-bit messages from the
     ATtiny host protocol. Z80 hardware has validated keyboard status/raw/char,
     mouse, and controller message paths.
   - Current software path: `utils\input snes [count]` prints adapter controller
     state-change messages with button names.
   - Controller state is available through `input_poll`; keep mappings and
     higher-level game policy app-local.
9. Compatibility experiments:
   - Optionally explore a CP/M or DOS compatibility loader/shim much later.
   - Keep any compatibility layer separate from the native JRE8BOS ABI so normal
     apps can continue to be recompiled from source for JRE8BOS.

## Additional Processor Ports

Todo:
- Add support for more CPU families.
- Initial candidates:
  - Motorola MC68B09P
  - Intel 8088/8086
  - Motorola 68000

Implementation thoughts:
- Keep the current platform split as the template:
  - `platform/<cpu>/common`
  - `platform/<cpu>/rom`
  - `platform/<cpu>/sys`
  - `platform/<cpu>/app`
- Define the portable OS contract before adding more ports. The more stable the boot-services/OS/app ABI is, the less each CPU port has to rediscover.
- MC68B09P is the next hardware/software port after the RTC timestamp work and
  portability audit. Start with a flat 64 KiB memory system and reset-time ROM
  overlay, retain the `$FE00` memory-mapped I/O page, and reserve a
  `$4000-$7FFF` optional bank window so it can implement the common data-bank
  API. The detailed plan is in
  `docs/wiring/6809_BREADBOARD_BRINGUP.md`.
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

## Interrupts

Interrupts were deliberately deferred during polling-based bring-up. The
cross-platform design, source priorities, vector prerequisites, and limitations
for 65C02, Z80, MC68B09P, 8088, 8086, and 68000 are now documented in
`INTERRUPT_ARCHITECTURE.md`.

Do not enable CPU interrupts yet. The 65C02 first needs stable RAM vectors after
ROM reclaim, and the Z80 needs resident IM 1 or IM 2 entry points. Interrupt
implementation follows the current portability audit and should start with one
forced diagnostic source, followed by UART RX and ATtiny `READY`.

## General Cleanup Items

Todo:
- Debug output is now controlled by one make variable, `DEBUGOUTPUT`, and is off
  by default. `DEBUGOUTPUT=1` enables boot/shell trace output and FAT diagnostics.
- The normal platform builds print ROM payload, padded ROM size, `STAGE0.BIN`,
  `SYSTEM.BIN`, and all `.COM` sizes.
- Top-level `6502` and `z80` builds now clean first, then enter a build target
  that is safe to run with make parallelism, for example `make -j4 z80`.
- Z80 `-create-app` is only needed for ROM padding/appmake output. Stage zero,
  resident system, and transient apps build byte-identical binaries without it,
  so those rules omit it to avoid extra build work and side artifacts.
- Keep ROM diagnostics minimal as new system features grow.
- Continue moving repeated app logic behind OS vectors when it clearly saves space.
- Keep narrow diagnostics and hardware controls app-local when they are not used
  by most of the resident system or app ecosystem.
- Remove stale duplicate app source files after aliases replace them. `TYPE.COM`
  is the built file-print app; `CAT` is a shell alias to `TYPE.COM`.
- Audit app-facing OS vectors before adding new ones. ABI `0x0014` removed unused
  app vectors for shell execution, raw console input, file stat, bounded string
  copy, tokenization, and directory changes.
- ABI `0x0015` removed resident 32-bit decimal formatting from the OS vector
  table. Apps that print 32-bit values should carry that formatter locally unless
  several resident-critical apps start sharing it.
- ABI `0x0016` added resident path resolution and path separator helpers. This
  grew resident images by only a few bytes because the resolver was already used
  internally, while shrinking the large FAT write apps by removing duplicate
  current-directory path code.
- ABI `0x0017` added resident FAT/media metadata cache invalidation. The verbose
  media-info display later moved to `LABEL.COM /v` so `DIR.COM` stays small.
- ABI `0x0018` changed the resident sequential-read API from one implicit open
  file to four explicit read-only handles. This is the first measured step toward
  a fuller native handle API; write handles remain future work.
- Current resident-size hotspots are FAT read/path/metadata, VERA SD/text,
  OS-service glue, shell command dispatch, parse helpers, and string helpers.
  Larger future savings will likely come from simplifying FAT metadata paths,
  reducing 32-bit arithmetic in FAT/media reporting where safe, or eventually
  using banked RAM/overlays. Most dead unlinked source files do not change RAM
  size, but should still be removed when they obscure the current design.
- Platform-specific assembly may be useful as a focused speed/size tool, but
  should be measured before and after. Best candidates are VERA SD 512-byte
  sector read/write loops, future SD/file-cluster-to-VERA DATA0 streaming, 512-byte
  buffer zero/copy helpers, 32-byte directory-entry fill/scan helpers, 11-byte
  raw 8.3 name compares, and small constant-shift helpers that replace expensive
  16/32-bit divide/modulo paths. Avoid rewriting broad FAT logic in assembly
  unless a benchmark shows the C path is the real limit.
- First performance experiment: measure the current C implementation before
  changing it, then replace obvious constant divide/modulo cases such as
  `/ 256`, `% 256`, `/ 512`, and `% 512` with shifts/masks where the values are
  unsigned and the transformation is exact. Rebuild, compare binary sizes, and
  rerun the same `BENCH.COM` workloads before considering assembly.
- Add a hardware timing/benchmark path before doing performance refactors. The
  goal is repeatable cycle or tick counts for commands such as `DIR`, block reads,
  file reads, file writes, copy, and VERA loads. Prefer machine-generated timing
  over subjective testing: a timer tick counter, a benchmark app/command that
  runs fixed workloads repeatedly, and optionally GPIO/VIA/8255 pin toggles for
  logic-analyzer measurement on paths where no timer exists yet.

Implementation thoughts:
- A `make size` or `make report` target would make it easier to see when a refactor helps or hurts.
- Keep ABI versions bumped whenever vectors change.
- Prefer adding new vector entries at the end of structs to reduce churn.
