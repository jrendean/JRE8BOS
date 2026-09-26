# Current GAL Decode

This note describes the GAL sources that match the current wired JRE6502 and
JREZ80 prototypes. Other GAL folders and candidate PLDs may be useful design
work, but they are not the active hardware map unless called out here.

## Active Sources

- 6502 active source: `src/firmware/IO/6502/6502Decoder.PLD`
- Z80 active source: `src/firmware/IO/Z80/Z80Decoder.PLD`

The `src/firmware/MMU` tree contains memory-management CPLD work, not the
CPU-local GAL set currently burned for the JRE6502 and JREZ80 prototypes.

## JRE6502 Active Decode

`6502Decoder.PLD` is a GAL22V10 decode for the current 6502 prototype.

Inputs:

- `PHI2`, `RW`, `RESET_N`
- `A15-A5`

Outputs:

- `/OE`, `/WE`
- `/RAM`, `/ROM`
- `ROM_DISABLED` feedback latch
- `/CS2` for VIA2 at `$FE20-$FE3F`
- `/CS3` for ACIA at `$FE40-$FE5F`
- `/CS4` for VERA at `$FE60-$FE7F`

Reset/boot map:

- `$0000-$7FFF`: RAM
- `$8000-$FDFF`: ROM
- `$FE00-$FEFF`: I/O page; no RAM or ROM selected
- `$FF00-$FFFF`: ROM

ROM reclaim:

- A write to `$8000-$80FF` while ROM is still enabled sets `ROM_DISABLED`.
- Current software writes `$04` to `$8003`; the GAL ignores the data value.
- After reclaim, `$0000-$FDFF` and `$FF00-$FFFF` are RAM. `$FE00-$FEFF` remains
  the I/O page.

## JREZ80 Active Decode

`Z80Decoder.PLD` is a GAL22V10 decode for the current Z80 prototype.

Inputs:

- `/RD`, `/WR`, `/MREQ`, `/IOREQ`, `RESET_N`
- `A15`, `A5-A7`
- pin 9 is external `ROM_DISABLED` from the memory CPLD
- pins 10-11 are currently unused GAL inputs

Outputs:

- `/GAL_ROM_SEL`, `/GAL_RAM_SEL`: memory-select outputs that feed the memory
  CPLD in the integrated build
- `/RAM_WE`
- `/IO1` at `$00-$1F`: memory-control select on pin 20
- `/IO2` at `$20-$3F`: 16550 UART block
- `/IO3` at `$40-$5F`: 8255/LCD/adapter GPIO block
- `/IO4` at `$60-$7F`: VERA block
- `/IO5` at `$80-$9F`: spare decoded block
- `/IO6` at `$A0-$BF`: spare decoded block
- `/IO7` at `$C0-$DF`: spare decoded block

Reset/boot map:

- `$0000-$7FFF`: ROM
- `$8000-$FFFF`: RAM

ROM reclaim:

- A write to the `$00-$1F` I/O block asserts `/IO1` on GAL pin 20, which the
  memory CPLD uses as the control-register select.
- Writing D0=1 to that control register sets CPLD `ROM_DISABLED`, which feeds
  back to GAL pin 9.
- After reclaim, RAM is selected for the full 64 KiB CPU-visible address space.
- The GAL memory-select outputs should not directly drive the ROM or SRAM chip
  enable pins when the memory CPLD is installed. They feed the CPLD
  `GAL_ROM_SEL_N` and `GAL_RAM_SEL_N` inputs; the CPLD drives the memory chips.

## Banking Fit

Do not try to turn the current GALs into complete bank registers.

The 6502 GAL has no clean spare output macrocells once `/OE`, `/WE`, `/RAM`,
`/ROM`, `ROM_DISABLED`, and the three device selects are preserved. It also has
no CPU data-bus inputs, so it cannot directly capture a bank number written by
software. Moving I/O addresses by itself does not solve that output-macrocell
pressure if the individual device selects stay inside the GAL.

The Z80 GAL has more breathing room: pins 10-11 are unused inputs and `/IO5`
through `/IO7` are spare decoded outputs. In the integrated CPLD path, pin 9 is
external `ROM_DISABLED` from the CPLD and pin 20 is recovered as `/IO1` for the
memory-control register. The GAL still lacks data-bus inputs, so arbitrary bank
values live in the memory CPLD.

Recommended split for both systems:

- Keep the CPU-card GAL as the ROM/RAM/I/O address decoder.
- Add one ATF1504AS-class memory CPLD for `ROM_DISABLED`, `BANK_EN`, the 5-bit
  RAM bank number, and 16 KiB window address selection.
- Let software write bank/control bits on the CPU data bus.
- Use a decoded write strobe to clock those bits into the bank/control hardware.
- Drive SRAM high address lines such as `A16-A18` from that bank/control state.
- Keep the eventual OS API common even if the 6502 and Z80 use different physical
  decode strobes on the first prototype.

For the 6502 prototype, preserving VIA2, ACIA, and VERA selects means banking
needs separate memory-management logic. For the Z80 prototype, a spare decoded
I/O select can probably become the bank-control strobe, but the bank register
itself should still be external to the active CPU GAL.

`docs/wiring/MEMORY_BANKING_GAL_PLAN.md` captures the planned next hardware
split in more detail, including how to regain the low/control I/O select that is
currently consumed by `ROM_DISABLED` feedback. The preferred WinCUPL project
source for the validated Z80 path is `src/firmware/MMU/Z80/Z80MMU.PLD`; the
matching 6502 draft lives at `src/firmware/MMU/6502/6502MMU.PLD`.
