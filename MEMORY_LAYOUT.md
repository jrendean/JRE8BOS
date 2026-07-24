# JRE8BOS Memory Layout

This document describes the current runtime memory layout by platform. It is the
place to check before moving linker origins, stacks, transient app space, OS
vectors, or hardware decode.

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
- `$8000-$FDFF`: ROM, except the `$8000-$80FF` write window used to latch ROM
  disabled
- `$FE00-$FEFF`: I/O page, no RAM or ROM selected
- `$FF00-$FFFF`: ROM, including CPU vectors

ROM linker/runtime layout:

- `$0000-$00FF`: zero page
- `$0100-$01FF`: 6502 hardware stack
- `$0200-$08B3`: current ROM C runtime RAM/BSS/data workspace
- `$08B4-$0FFF`: ROM C stack margin
- `$1000`: ROM stack top and load address for `STAGE0.BIN`
- `$7000-$700C`: ROM-prepared stage-zero handoff parameters
- `$7010-$70CF`: ROM-prepared `SYSTEM.BIN` sector list, up to 96 sectors
- `$8000-$FFFF`: ROM image
- `$FF80`: boot-services vector table
- `$FFFA-$FFFF`: CPU vectors
- `$FE20-$FE3F`: VIA2
- `$FE40-$FE5F`: ACIA
- `$FE60-$FE7F`: VERA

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

- `$0000-$0019`: cc65 zero-page runtime variables
- `$0100-$01FF`: 6502 hardware stack
- `$1000-$23B6`: current stage-zero code/data image
- `$6F00`: stage-zero C stack top
- `$7000-$700C`: handoff parameters from ROM
- `$7010-$70CF`: `SYSTEM.BIN` sector list
- `$8000-$80FF`: ROM-disable control window before reclaim; RAM after reclaim
- `$8100`: resident `SYSTEM.BIN` load and entry address
- `$FE00-$FEFF`: I/O page
- `$FF00-$FFFF`: RAM after ROM reclaim, except CPU vectors must remain sensible
  for the current interrupt/reset model

Stage-zero behavior:

- writes the ROM-disable control address and reclaims `$8000-$FFFF` as RAM
- initializes serial-only diagnostics and initializes VERA SD block access from
  RAM before raw sector reads
- reads the ROM-prepared sector list into `$8100`
- jumps to `$8100`

Current measured stage-zero size:

- `STAGE0.BIN`: 5047 bytes
- loaded range: `$1000-$23B6`
- free space before sector list at `$7000`: 19529 bytes

### 6502 Resident System

Resident system linker/runtime layout:

- `$0000-$0019`: cc65 zero-page runtime variables
- `$0100-$01FF`: 6502 hardware stack
- `$2000-$27FF`: low reserved workspace and future memory-management metadata
- `$2800-$37FF`: resident BSS/workspace, kept outside the transient app region
- `$3800-$3FFF`: reserved gap before the transient app region
- `$4000-$7EFF`: transient `.COM` app load region
- `$7F00-$7FFF`: guard page below the resident OS vectors/work area
- `$7F00`: resident system C stack top
- `$8000-$8077`: OS vector table
- `$8078-$807A`: OS machine call gate
- `$8080-$80DF`: transient command-line buffer
- `$80E0-$80EF`: transient app cache metadata
- `$8100-$FDFF`: resident system code, rodata, data, and small BSS region
- `$FE00-$FEFF`: I/O page
- `$FF00-$FFFF`: RAM after ROM reclaim

Current measured resident size:

- `SYSTEM.BIN`: 20439 bytes
- loaded range: `$8100-$D0D6`
- free space before I/O page: 11561 bytes

The resident system still calls the ROM-reclaim service during startup, but stage
zero has already reclaimed ROM before loading it. This keeps startup idempotent
for now.

### 6502 Transient Apps

6502 apps are fixed-address `.COM` images:

- load address: `$4000`
- max size enforced by shell: `$3F00` bytes
- current app linker config: `src/platform/6502/app/transient.cfg`
- apps call the OS table at `$8000` and the BDOS-style call gate at `$8078`

This low app region is intentionally below the resident system so apps no longer
overwrite the high resident OS.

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

ROM linker/runtime layout:

- `$0000`: ROM code origin
- `$7E00`: boot-services vector table
- `$8000`: ROM BSS origin
- `$FEFF`: ROM stack top, keeping `$FF00-$FFFF` reserved for runtime state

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
so the handoff data does not overlap the resident load target.

- `$FC00-$FCFF`: stage-zero BSS lane
- `$83FF`: stage-zero stack top
- `$8800-$880C`: ROM-prepared stage-zero handoff parameters
- `$8810-$88CF`: ROM-prepared `SYSTEM.BIN` sector list, up to 96 sectors
- `$8400`: resident `SYSTEM.BIN` load and entry address
- `$E700-$F8A1`: current stage-zero code/data image
- `$FC00`: current high-stage safety limit used by the build, because stage-zero
  BSS begins there

Stage-zero behavior:

- writes the ROM-disable I/O sequence and reclaims `$0000-$7FFF` as RAM
- initializes serial-only diagnostics and initializes VERA SD block access from
  RAM before raw sector reads
- reads the ROM-prepared sector list into `$8400`
- jumps to `$8400`

Current measured stage-zero size:

- `STAGE0.BIN`: 4514 bytes
- loaded range: `$E700-$F8A1`
- free space before high-stage limit at `$FC00`: 862 bytes

### Z80 Resident System

Resident system linker/runtime layout:

- `$2000-$27FF`: low reserved workspace and future memory-management metadata
- `$2800-$3FFF`: resident BSS/workspace
- `$4000-$7FFF`: transient `.COM` app load region
- `$8400-$E6FF`: resident system code, rodata, and data before it would overlap
  the stage-zero image during boot
- `$83FF`: resident system stack top
- `$F800-$FCFF`: high runtime/state reserve; resident BSS no longer lives here
- `$FD00-$FD7F`: OS vector table
- `$FD80-$FD82`: OS machine call gate
- `$FE00-$FE5F`: transient command-line buffer
- `$FE80-$FE8F`: transient app cache metadata
- `$FF00-$FFFF`: currently reserved runtime/high state area

Current measured resident size:

- `SYSTEM.BIN`: 17414 bytes
- loaded range: `$8400-$C805`
- free space before high runtime/state reserve: 12282 bytes
- free space before stage-zero overlap during boot: 7930 bytes

Z80 stage zero disables ROM with an I/O write, then uses RAM for the full 64 KiB
CPU-visible address space.

### Z80 Transient Apps

Z80 apps are fixed-address `.COM` images:

- load address: `$4000`
- max size enforced by shell: `$3800` bytes
- current app memory file: `src/platform/z80/app/transient_memory.asm`
- app BSS origin: `$7800`
- apps call the OS table at `$FD00` and the BDOS-style call gate at `$FD80`

## Notes For Future Movement

- The 6502 resident high system area is intentionally tight right now but no
  longer competes with ROM or transient apps.
- The current 6502 resident file window is `$8100-$FDFF`, ending before the I/O
  page. Resident BSS/workspace now lives at `$2800-$37FF`, leaving `$4000-$7FFF`
  as the transient app window and future bank-window candidate space.
- The 6502 stage-zero image is intentionally separate from `SYSTEM.BIN`, so
  resident growth is constrained by the real `$8100-$F8FF` system window rather
  than a temporary low-RAM load window.
- The build validates that the 6502 ROM has at least 1024 bytes between current
  ROM RAM/BSS/data use and the stage-zero load/stack address, because the ROM FAT
  and SD path has a non-trivial C call chain.
- FAT read/path/metadata support remains resident. FAT write/create/delete/rename
  operations are split into operation-specific modules and linked by the transient
  apps that need them.
- LCD, LED, raw block diagnostics, and dump-formatting helpers are linked into
  the small set of apps that use them rather than into the resident system.
- Resident builds also omit platform register dumps, unused VERA color/border/text
  wrapper functions, and the old `fat_read_file` compatibility wrapper.
- Both platforms now use the same resident naming direction: `SYSTEM.BIN` for the
  resident image, with a tiny stage that avoids carrying full FAT code.
- Stage-zero handoff code should stay platform-neutral; platform differences
  should live in linker maps, startup files, and memory-control hooks.
- Future banked RAM work should update this document before changing linker maps
  or GAL decode. Current `$4000` app placement is a convenient flat-memory choice,
  not a final bank-select hardware decision.
