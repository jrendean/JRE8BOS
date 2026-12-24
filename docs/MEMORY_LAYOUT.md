# JRE8BOS Memory Layout

This document describes the current runtime memory layout by platform. It is the
place to check before moving linker origins, stacks, transient app space, OS
vectors, or hardware decode.

2026-12-24 wheel preference: resident SYSTEM.BIN is 31,997 bytes on 6502
(three bytes below its $8100-$FDFF limit) and 26,949 bytes on Z80. No memory
windows or public vectors change. Further 6502 resident features need reclaimed
space. [Storage, static-local scope and checks](sdk/INPUT_PREFERENCES.md).

2026-12-06 shared picker: current 6502/Z80 apps may exclusively use the reserved
post-boot **$1000–$25FF auxiliary window**. Its boot contents are retired after
SYSTEM starts; live resident workspace below $1000 and at/above $2600 remains
protected. FPICK uses this window while browsing; MODPLAY replaces it with
immutable PCMGAIN maps at $1100 before playback. These phases cannot overlap.
The existing coarse MEM labels still classify this as reserved/boot scratch;
it is not unowned heap or another bank. No ROM/SYSTEM ABI change is needed.
The editors also reuse disjoint spans of flat $4000–$41FF scratch for their
79-byte render line and temporary buffer switch, with no nested loader use.
[Ownership, bounds, measured artifacts and checks](sdk/FILE_PICKER.md).

2026-12-03 MOD upgrade: ABI 002F widens private sequential file positions and
adds shrink-only bank-object truncation. MODPLAY retains the 512-byte stack
gate, places loader state/workspace below $4000 and releases unused packed
sample banks. See [measurements and placement](completed/audio/MODPLAY_PERFORMANCE.md).

## 6502

Current 6502 boot artifacts:

- ROM image: `output/rom/6502/rom_burn.bin`
- Stage-zero loader: `output/6502/stage0.bin`, copied to SD as `STAGE0.BIN`
- Resident system: `output/6502/system.bin`, copied to SD as `SYSTEM.BIN`
- Apps: `output/6502/*.COM`, copied to SD as `.COM` files

Host validation: `make validate` checks the fixed memory boundaries described
here before hardware flashing.

### 6502 Reset And ROM Boot

Hardware decode before ROM reclaim:

- `$0000-$7FFF`: RAM
- `$8000-$FDFF`: ROM
- `$FE00-$FEFF`: I/O page, no RAM or ROM selected
- `$FF00-$FFFF`: ROM, including CPU vectors

The active 6502 GAL source is `src/firmware/IO/6502/6502Decoder.PLD`.

ROM linker/runtime layout:

| Start | End | Use |
| --- | --- | --- |
| `$0000` | `$00FF` | zero page |
| `$0100` | `$01FF` | 6502 hardware stack |
| `$0200` | `$08B3` | current ROM C runtime RAM/BSS/data workspace |
| `$08B4` | `$0FFF` | ROM C stack margin |
| `$1000` | `$1000` | ROM stack top and load address for `STAGE0.BIN` |
| `$7000` | `$700C` | ROM-prepared stage-zero handoff parameters |
| `$7010` | `$70CF` | ROM-prepared `SYSTEM.BIN` sector list, up to 96 sectors |
| `$8000` | `$FDFF` | ROM image |
| `$FE00` | `$FE1F` | MMU control register |
| `$FE20` | `$FE3F` | 16550 UART |
| `$FE40` | `$FE5F` | reserved 8255 slot |
| `$FE60` | `$FE7F` | VERA |
| `$FF80` | `$FF99` | boot-services vector table |
| `$FFFA` | `$FFFF` | CPU vectors |

```text
6502 reset / ROM boot
$FFFF +----------------------+ CPU vectors
      | ROM image            |
$FF80 | boot-services table  |
      |                      |
$FE60 | VERA                 |
$FE40 | reserved 8255        |
$FE20 | 16550 UART           |
$FE00 | MMU control          |
      |                      |
$8000 | ROM                  |
      +----------------------+
$7010 | SYSTEM sector list   |
$7000 | handoff params       |
      | free RAM             |
$1000 | STAGE0 load/stack    |
      | ROM C stack margin   |
$0200 | ROM C workspace      |
$0100 | 6502 CPU stack       |
$0000 | zero page            |
      +----------------------+
```

ROM behavior:

- initializes serial console and VERA text assets
- initializes FAT media from VERA SD
- finds `SYSTEM.BIN` and builds a raw sector list from its FAT chain
- loads `STAGE0.BIN` to `$1000`
- jumps to `$1000`
- remains in the ROM monitor if system load fails

### 6502 Stage Zero

Stage zero is intentionally small and does not contain FAT parsing. ROM gives it a
prepared sector list for `SYSTEM.BIN`; stage zero only reclaims ROM and reads raw
sectors through the VERA SD block path.

| Start | End | Use |
| --- | --- | --- |
| `$0000` | `$0019` | cc65 zero-page runtime variables |
| `$0100` | `$01FF` | 6502 hardware stack |
| `$1000` | `$23C8` | current stage-zero code/data image |
| `$6F00` | `$6F00` | stage-zero C stack top |
| `$7000` | `$700C` | handoff parameters from ROM |
| `$7010` | `$70CF` | `SYSTEM.BIN` sector list |
| `$8000` | `$80FF` | ROM before reclaim; RAM after reclaim |
| `$8100` | `$8100` | resident `SYSTEM.BIN` load and entry address |
| `$FE00` | `$FEFF` | I/O page |
| `$FF00` | `$FFFF` | RAM after ROM reclaim, except CPU vectors must remain sensible for the current interrupt/reset model |

```text
6502 stage zero
$FFFF +----------------------+ RAM after ROM reclaim
$FE00 | I/O page             |
      +----------------------+
$8100 | SYSTEM.BIN target    |
$8000 | ROM-disable / RAM    |
      | free RAM             |
$7010 | SYSTEM sector list   |
$7000 | handoff params       |
$6F00 | stage0 C stack top   |
      | free RAM             |
$1000 | STAGE0 image         |
$0100 | 6502 CPU stack       |
$0000 | zero page            |
      +----------------------+
```

Stage-zero behavior:

- writes `$01` to the MMU control register at `$FE00` and reclaims high ROM space as RAM
- initializes serial-only diagnostics and initializes VERA SD block access from
  RAM before raw sector reads
- reads the ROM-prepared sector list into `$8100`
- jumps to `$8100`

Current measured stage-zero size:

- `STAGE0.BIN`: 5260 bytes
- loaded range: `$1000-$248B`
- free space before sector list at `$7000`: 19316 bytes

### 6502 Resident System

Resident system linker/runtime layout:

| Start | End | Use |
| --- | --- | --- |
| `$0000` | `$0019` | cc65 zero-page runtime variables |
| `$0100` | `$01FF` | 6502 hardware stack |
| `$2000` | `$25FF` | low reserved workspace and future memory-management metadata |
| `$2600` | `$2BFF` | resident BSS/workspace currently used |
| `$2C00` | `$2CFF` | guard page between resident workspace and transient apps |
| `$2D00` | `$7EFF` | transient `.COM` app load region |
| `$7F00` | `$7FFF` | resident system C stack and guard page below OS vectors |
| `$8000` | `$8077` | OS vector table |
| `$8078` | `$807A` | OS machine call gate |
| `$8080` | `$80DF` | transient command-line buffer |
| `$80E0` | `$80EF` | transient app cache metadata |
| `$8100` | `$FDFF` | resident system code, rodata, data, and small BSS region |
| `$FE00` | `$FEFF` | I/O page |
| `$FF00` | `$FFFF` | RAM after ROM reclaim |

```text
6502 resident system
$FFFF +----------------------+ reclaimed high RAM
$FE00 | I/O page             |
$FDFF |                      |
      | SYSTEM.BIN room      |
$8100 | SYSTEM.BIN loaded    |
$80E0 | transient cache      |
$8080 | command line         |
$8078 | OS call gate         |
$8000 | OS vectors           |
$7F00 | C stack / guard      |
$2D00 | transient apps       |
$2C00 | low guard page       |
$2600 | resident BSS/work    |
$2000 | reserved workspace   |
$0100 | 6502 CPU stack       |
$0000 | zero page            |
      +----------------------+
```

Current measured resident size:

- `SYSTEM.BIN`: 31681 bytes (2026-11-25 bounded bank-object write API)
- loaded range: `$8100-$FCC0`
- free space before I/O page: 319 bytes

The resident system still calls the ROM-reclaim service during startup, but stage
zero has already reclaimed ROM before loading it. This keeps startup idempotent
for now.

### 6502 Transient Apps

6502 apps are fixed-address `.COM` images:

- load address: `$2D00`
- max size enforced by shell: `$5200` bytes
- current app linker config: `src/platform/6502/app/transient.cfg`
- apps call the OS table at `$8000` and the BDOS-style call gate at `$8078`

This low app region is intentionally below the resident system so apps no longer
overwrite the high resident OS.

BASIC has a fixed frontend/context below `$4000`, a flat-only 512-byte scratch
at `$4000-$41FF`, and one code overlay at `$4200-$7CFF`. The `$7D00-$7EFF`
512-byte stack gate remains. The matching private format-13 package contains
BASIC.COM, BASIC.OVL, BASICCTL.OVL, BASICDEV.OVL, BASICIO.OVL, BASICSTR.OVL,
BASICMEM.OVL and FWRITE.OVL. Current fixed frontend BSS is 632/638 bytes on
6502/Z80, ending at `$3FE8` / `$3DDD`; see APP_OVERLAYS.md for measured module bounds.

Two 65,535-byte source/cache objects consume eight banks/two catalog slots;
the source limit remains 32,767 bytes. The optional
numeric-array object consumes two more banks/one slot. The optional string
object reserves 65,535 bytes (four banks/one slot): 26 scalar double records,
a 130-byte array directory and space for 101 string-array elements in total.
Each value remains limited to 255 bytes. Everything active uses fourteen banks and
all four catalog slots. Flat scratch holds either LOAD's sector workspace or
a resolved string-commit mailbox; these operations do not overlap. Source/value bank
transfers and code snapshots share fixed 96-byte bounce storage. The shared FAT writer retains its 64-byte requests. Modules switch only after returning
to the fixed dispatcher, which follows chained requests before engine resume.
See [APP_OVERLAYS.md](sdk/APP_OVERLAYS.md) for ownership, publication rules and ABI.

VI uses a fixed context below `$4000`, one editor/writer overlay at
`$4200-$7CFF` and the same stack gate. Its 32,767-byte document reserves two
banks; the checked editor code cache reserves one more. Two catalog slots
suffice. Current measured payload/BSS limits are in [VI.md](apps/VI.md).

## Z80

Current Z80 boot artifacts:

- ROM image: `output/rom/z80/rom_burn.bin`
- Stage-zero loader: `output/z80/stage0.bin`, copied to SD as `STAGE0.BIN`
- Resident system: `output/z80/system.bin`, copied to SD as `SYSTEM.BIN`
- Apps: `output/z80/*.COM`, copied to SD as `.COM` files

Host validation: `make validate` checks the fixed memory boundaries described
here before hardware flashing.

Z80 now uses the same stage-zero/sector-list boot contract and SD artifact names
as 6502: `STAGE0.BIN` as the tiny loader and `SYSTEM.BIN` as the resident image.

### Z80 Reset And ROM Boot

Hardware decode before ROM reclaim:

- `$0000-$7FFF`: ROM
- `$8000-$FFFF`: RAM

The active Z80 GAL source is `src/firmware/IO/Z80/Z80Decoder.PLD`. It reclaims ROM
when the CPU performs any I/O cycle in `$00-$1F`; the software uses an output
write for clarity, but the GAL equation is not data-value-dependent.

ROM linker/runtime layout:

| Start | End | Use |
| --- | --- | --- |
| `$0000` | `$7DFF` | ROM code/image |
| `$7E00` | `$7E19` | boot-services vector table |
| `$8000` | `$FEFF` | ROM BSS/workspace and stack area |
| `$FEFF` | `$FEFF` | ROM stack top |
| `$FF00` | `$FFFF` | reserved runtime/high state |

```text
Z80 reset / ROM boot
$FFFF +----------------------+ reserved high state
$FEFF | ROM stack top        |
      | ROM BSS/workspace    |
$8000 | RAM                  |
      +----------------------+
$7E00 | boot-services table  |
      | ROM image            |
$0000 | reset / ROM code     |
      +----------------------+
```

ROM behavior:

- initializes serial console and VERA text assets
- initializes FAT media from VERA SD
- finds `SYSTEM.BIN` and builds a raw sector list from its FAT chain
- loads `STAGE0.BIN` to `$E700`
- jumps to `$E700`
- remains in the ROM monitor if system load fails

### Z80 Stage Zero

Stage zero is loaded high because Z80 ROM occupies `$0000-$7FFF` before reclaim.
It copies the ROM handoff sector list locally before reading the resident image,
so the handoff data does not overlap the resident load target. If the resident
image grows into the old stage-zero code range, stage zero reads those overlapping
sectors into a low scratch buffer and then runs a tiny low-RAM trampoline to copy
that buffered tail over `$E700+` and jump to `SYSTEM.BIN`.

| Start | End | Use |
| --- | --- | --- |
| `$0000` | `$7FFF` | RAM after ROM reclaim |
| `$1F00` | `$1F0D` | low trampoline used only when copying a resident tail over old stage zero |
| `$2000` | `$31FF` | low scratch buffer for resident sectors that overlap old stage zero |
| `$83FF` | `$83FF` | stage-zero stack top |
| `$8400` | `$8400` | resident `SYSTEM.BIN` load and entry address |
| `$8800` | `$880C` | ROM-prepared stage-zero handoff parameters |
| `$8810` | `$88CF` | ROM-prepared `SYSTEM.BIN` sector list, up to 96 sectors |
| `$E700` | `$FA1C` | current stage-zero code/data image |
| `$FC00` | `$FCFF` | stage-zero BSS lane |

```text
Z80 stage zero
$FFFF +----------------------+ free/high state
$FC00 | stage0 BSS           |
      | free RAM             |
$E700 | STAGE0 image         |
      | SYSTEM.BIN max room  |
$8810 | SYSTEM sector list   |
$8800 | handoff params       |
$8400 | SYSTEM.BIN target    |
$83FF | stage0 stack top     |
      | RAM after reclaim    |
$2000 | tail scratch buffer  |
$1F00 | tail copy trampoline |
$0000 | RAM after reclaim    |
      +----------------------+
```

Stage-zero behavior:

- writes the ROM-disable I/O sequence and reclaims `$0000-$7FFF` as RAM
- initializes serial-only diagnostics and initializes VERA SD block access from
  RAM before raw sector reads
- reads the ROM-prepared sector list into `$8400`
- buffers any sectors that would overwrite active stage-zero code, then copies
  that buffered tail over old stage-zero memory from a low-RAM trampoline
- jumps to `$8400`

Current measured stage-zero size:

- `STAGE0.BIN`: 4893 bytes
- loaded range: `$E700-$FA1C`
- free space before high-stage limit at `$FC00`: 483 bytes

### Z80 Resident System

Resident system linker/runtime layout:

| Start | End | Use |
| --- | --- | --- |
| `$2000` | `$25FF` | low reserved workspace and future memory-management metadata |
| `$2600` | `$2BFF` | resident BSS/workspace currently used |
| `$2C00` | `$2CFF` | guard page between resident workspace and transient apps |
| `$2D00` | `$3FFF` | transient `.COM` app code/data below the bank window |
| `$4000` | `$7FFF` | 16 KiB bank window when enabled; flat RAM/transient area when disabled |
| `$7800` | `$7FFF` | transient app BSS region while the bank window is disabled |
| `$8000` | `$83FF` | resident system stack lane |
| `$8400` | `$F7FF` | resident system code, rodata, and data; stage-zero overlap is handled during boot |
| `$F800` | `$FCFF` | high runtime/state reserve; resident BSS no longer lives here |
| `$FD00` | `$FD7F` | OS vector table |
| `$FD80` | `$FD82` | OS machine call gate |
| `$FE00` | `$FE5F` | transient command-line buffer |
| `$FE80` | `$FE8F` | transient app cache metadata |
| `$FF00` | `$FFFF` | currently reserved runtime/high state area |

```text
Z80 resident system
$FFFF +----------------------+ reserved high state
$FE80 | transient cache      |
$FE00 | command line         |
$FD80 | OS call gate         |
$FD00 | OS vectors           |
$F800 | high state reserve   |
      | free after boot      |
$E700 | stage0 old location  |
      | SYSTEM.BIN room      |
$8400 | SYSTEM.BIN loaded    |
$8000 | system stack lane    |
$7800 | app BSS / bank win   |
$4000 | 16K bank window      |
$2D00 | transient low        |
$2C00 | low guard page       |
$2600 | resident BSS/work    |
$2000 | reserved workspace   |
      | RAM                  |
$0000 | RAM                  |
      +----------------------+
```

Current measured resident size:

- `SYSTEM.BIN`: 26369 bytes (2026-11-25 bounded bank-object write API)
- loaded range: `$8400-$EB00`
- free space before high runtime/state reserve: 3327 bytes
- sector-rounded free space before high runtime/state reserve: 3072 bytes
- current resident tail buffered over old stage-zero memory during boot: 1536 bytes

The Z80 and 6502 VERA SD block paths use platform-specific assembly for the
512-byte read/write payload loops behind the portable block driver interface.
ROM and stage zero link the read loop only; the resident system links read and
write; write-capable transient apps link the write loop only when they carry
app-local SD write support.

Z80 stage zero disables ROM with an I/O write, then uses RAM for the full 64 KiB
CPU-visible address space. The old stage-zero address range is reclaimed after
handoff; it is either free RAM or occupied by the upper tail of `SYSTEM.BIN` if
the resident image grows that large.

The Z80 memory-card CPLD can enable a 16 KiB bank window at `$4000-$7FFF`.
OS bank `$04` currently holds the boot/mount sector at `$4000-$41FF`; it is
mapped only for FAT initialization and then restored to flat memory. The active
FAT work sector remains flat. Resident OS bank helpers select a bank, perform
byte access inside that window, and restore flat mode before returning. The
transient cleanup path also restores flat mode after every app exit so the shell
does not load the next `.COM` into a selected bank by accident. Moving the FAT
work sector requires a transfer bridge because this same window overlaps
transient app code/data.

ABI `0x002A` exposes allocation, catalog-object operations, and a safe
file-to-app-bank read, not a raw app-facing bank-select call. Normal apps obtain
banked storage through the allocator/object API and read it through bounded
object reads. Raw mapping stays inside `BANK.COM`, because a normal transient
`.COM` can have code or read-only data in `$4000-$7FFF` and would corrupt its
own execution path if the window stayed enabled.
ABI `0x002E` also provides bounded object writes from buffers outside the window;
mutable clients need no raw map call. Both current CPU banking backends are
hardware-established; this new write service still needs hardware acceptance.

Both `ECHO > FILE` and `ECHO >> FILE` are application-local. `ECHO.COM` links
the replacement, append, and FAT/SD-write implementation, so `SYSTEM.BIN` does
not retain generic file-write code.

`BANK.COM` links its local raw-bank helper before the command implementation, so
the helper itself remains below `$4000`. It can enable the window, access it,
and restore flat mode before returning to the rest of the app, whose code and
read-only data may occupy `$4000-$7FFF`. Its BSS/static writable storage starts
at `$7800`, above the bank window.

Bank policy after the first OS integration:

| Banks | Use |
| --- | --- |
| `$00-$03` | fixed 64 KiB image overlap; not app scratch |
| `$04-$07` | reserved for resident OS services |
| `$08-$1F` | app-accessible extended RAM pool |

This policy is enforced by the resident allocation/object OS vectors. Future resident
OS code can add private helpers for the OS-reserved banks without exposing those
banks as general app memory.

The resident OS owns a small app-bank allocation bitmap for `$08-$1F`.
`BANK POOL`, `BANK ALLOC`, and `BANK FREE <bank>` expose that state for bring-up.
Allocation does not clear SRAM contents yet; banks retain power-up or previous
test data until explicitly overwritten.
The Z80 resident uses the first 512 bytes of OS bank `$04` as the boot/mount
sector during FAT initialization. The app-bank allocation bitmap and object
catalog remain resident software state; they are small, frequently accessed, and
do not justify extra mapper traffic.
The resident OS also owns a small volatile banked-object catalog. It can track
up to four loaded objects, with up to four 16 KiB banks per object. The catalog
stores object id, 8.3-style display name, byte size, and bank list; it is cleared
on reboot or resident OS initialization.

The first data workflow is `BANK LOAD <file> [bank]`, which streams a file into
consecutive app banks starting at `$08` by default, and `BANK DUMP <bank>
[offset] [len]`, which reads bytes back through the OS bank API.
When no bank argument is supplied, `BANK LOAD <file>` allocates app banks from
the resident pool, registers a catalog object, and reports the object id plus
the bank list. `BANK LIST` shows registered objects, and
`BANK RELEASE <id>` frees an object's banks back to the app pool. Object-owned
banks cannot be released with `BANK FREE`; this prevents catalog entries from
pointing at subsequently reused RAM.
`BANK ODUMP <id> [offset] [len]` reads catalog-object data by linear object
offset through the object block-read ABI, so callers do not need to know which
physical bank contains each byte.
`BANK DUMP <bank> [offset] [len]` uses `BANK.COM`'s local raw-bank helper. Its
destination buffer must not overlap `$4000-$7FFF`; Z80 apps should
use stack or low-memory buffers for banked reads, not writable BSS in the app
BSS lane at `$7800`.
`BANK LOAD` uses the resident C `mem_bank_file_read` service to map one validated
target bank while VERA SD reads directly into the bank window, then restores flat
mode before returning. The underlying Z80 SD payload loop remains private
platform assembly; the app sees only the portable C OS vector. This avoids both
a temporary file-transfer buffer and a second RAM copy.
`TYPE.COM @<id>` is the first normal app consumer of the catalog path; it
streams a loaded object through the same object block-read ABI.
Destructive `BANK WRITE`, `BANK VERIFY`, and `BANK TEST` commands refuse
allocated banks so diagnostic patterns cannot overwrite loaded objects.
Supplying a bank keeps the older raw contiguous diagnostic path and does not
mark allocator or catalog state.
`BANK SELECT <bank>` checks app-bank policy and reports `ok`, `reserved`,
`range`, or `unsupported`; it is not a persistent mapper.

### Z80 Transient Apps

Z80 apps are fixed-address `.COM` images:

- load address: `$2D00`
- max size enforced by shell: `$4B00` bytes
- current app memory file: `src/platform/z80/app/transient_memory.asm`
- app BSS origin: `$7800`
- apps call the OS table at `$FD00` and the BDOS-style call gate at `$FD80`

## Notes For Future Movement

- The 6502 resident high system area is intentionally tight right now but no
  longer competes with ROM or transient apps.
- The current 6502 resident file window is `$8100-$FDFF`, ending before the I/O
  page. Ordinary resident BSS lives at `$0200-$0FFF`; high workspace occupies
  `$2600-$2CFF` before the `$2D00-$7EFF` transient app window. Bank-switching
  primitives and their bounce buffer remain outside `$4000-$7FFF`.
- The 6502 stage-zero image is intentionally separate from `SYSTEM.BIN`, so
  resident growth is constrained by the real `$8100-$F8FF` system window rather
  than a temporary low-RAM load window.
- If the final 6502 `SYSTEM.BIN` sector would extend into the `$FE00-$FEFF` I/O
  page, stage zero reads that sector into `$2600` workspace and copies only the
  file's valid tail bytes below `$FE00`.
- The build validates that the 6502 ROM has at least 1024 bytes between current
  ROM RAM/BSS/data use and the stage-zero load/stack address, because the ROM FAT
  and SD path has a non-trivial C call chain.
- FAT read/path support remains resident. File creation for `TOUCH.COM` is the
  sole resident write ABI call. File replace/append, delete, rename, directory
  create/remove, attribute updates, copy streaming, volume-label writes, and
  verbose media/label reporting remain operation-specific modules linked by the
  transient apps that need them.
- LCD, LED, raw block diagnostics, and dump-formatting helpers are linked into
  the small set of apps that use them rather than into the resident system.
- Resident builds also omit platform register dumps, unused VERA color/border/text
  wrapper functions, and the old `fat_read_file` compatibility wrapper.
- Both platforms now use the same resident naming direction: `SYSTEM.BIN` for the
  resident image, with a tiny stage that avoids carrying full FAT code.
- Stage-zero handoff code should stay platform-neutral; platform differences
  should live in linker maps, startup files, and memory-control hooks.
- The validated banking contract is complete: Z80 allocation, object lifetime,
  direct file-to-bank loading, and normal-app object reads use the resident C
  API. The 6502 compiles the same surface and awaits hardware wiring/validation.
  Full FAT-workspace relocation is optional filesystem work, not a missing
  banking feature. Future banked RAM work should update this document before
  changing linker maps or GAL decode. `docs/wiring/complete/CURRENT_GAL_DECODE.md` records the active
  JRE6502/JREZ80 GAL sources and the current banking fit. Current `$2D00` app
  placement is a convenient flat-memory choice, not a final bank-select hardware
  decision.

BASIC's engine snapshot across non-editing commands reuses the inactive source object. It is invalidated before numbered edits and source LOAD; active source and all capacities are unchanged. See APP_OVERLAYS.md for fallback and ownership.
