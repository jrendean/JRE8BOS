# 6502 Low-I/O Memory Plan

> Superseded for the current rebuild. The active design retains the `$FE00`
> page and is documented in `../../completed/6502_MINIMAL_BRINGUP.md`; this file remains as
> design history.

This is one possible 6502 memory-map direction for making `SYSTEM.BIN` growth,
ROM reclaim, and later RAM banking cleaner. It is not the active hardware map
until the linker maps, platform constants, and GAL equations are updated with it.

Important correction: this exact `$0200-$02FF` decode cleans up the memory map,
but it does not free GAL pins. An exact page decode still needs enough address
inputs to prove that the CPU is in that page. Pin savings require a broader or
mirrored decode, an external decoder/latch, or a larger programmable device.

## Goal

Move 6502 memory-mapped I/O out of `$FE00-$FEFF` and into one low page above
zero page and the CPU stack:

- `$0000-$00FF`: zero page RAM
- `$0100-$01FF`: 6502 hardware stack RAM
- `$0200-$02FF`: I/O and control page
- `$0300-$7FFF`: low RAM
- `$8000-$FFFF`: ROM during boot, then RAM after ROM is disabled

After ROM is disabled, almost the entire high half becomes usable RAM. That gives
the resident system a natural high-memory home and leaves the top bytes for CPU
vectors/trampolines as needed.

## Proposed Low-I/O Page

The slot layout keeps the existing 32-byte decode pattern and chip-select pins:

- `$0200-$021F`: control window; write here disables/reclaims ROM
- `$0220-$023F`: VIA2 on existing `CS2`
- `$0240-$025F`: ACIA on existing `CS3`
- `$0260-$027F`: VERA on existing `CS4`
- `$0280-$02FF`: reserved for later hardware control/banking work

The ROM-disable control write value remains ignored by the GAL. Software should
still write a small nonzero value, but only the address decode matters.

## Why This Helps

- `$FE00-$FEFF` no longer has to be excluded from high RAM after ROM reclaim.
- `/ROM` can be a simple high-half select while ROM is enabled.
- `/RAM` can be much simpler: low RAM except the low-I/O page, plus high RAM
  once ROM is disabled.
- The high-half address space becomes available for the resident system body,
  OS vectors, buffers, and high BSS.
- Future bank-control decode can be planned around a single low control page.

## Pin-Budget Reality

The current exact high-I/O map at `$FE00-$FEFF` uses address inputs through A8
to prove the page. The exact low-I/O map at `$0200-$02FF` also uses address
inputs through A8 for the same reason. Moving the page low is good for reclaimed
high RAM, but not by itself for pin count.

The useful pin-saving levers are different:

- Use a broad/mirrored I/O region so the GAL can ignore some address bits.
- Use one GAL output as an I/O-page enable and let an external `74HC138` or
  similar decoder create the individual device chip-selects from A5-A7.
- Use one GAL output as a write strobe for an external bank/control latch, with
  CPU data bits feeding the RAM A16-A18 bank lines.
- Move ROM-disabled state and bank state into an external latch so GAL pins are
  used for selects rather than state storage.
- Replace the GAL with a larger CPLD if future hardware needs all of: ROM/RAM
  decode, several I/O chip-selects, ROM disable, and bank-register control in one
  device.

## Alternative: Mirrored High Control Block

If the priority is freeing address-input pins rather than preserving one exact
I/O page, a better GAL-only candidate is a mirrored high control block:

- Decode `$F000-$FFFF` using A15-A12 only.
- Continue using A7-A5 for 32-byte device slots.
- Ignore A11-A8, so each slot mirrors every `$0100` bytes inside `$F000-$FFFF`.
- Leave the A7-A5 slot containing CPU vectors unassigned so `$FFFx` remains
  ROM/RAM, not I/O.

Example slots:

- `$F000+$xx00-$xx1F`: control/ROM-disable/bank-latch write
- `$F000+$xx20-$xx3F`: VIA2
- `$F000+$xx40-$xx5F`: ACIA
- `$F000+$xx60-$xx7F`: VERA
- `$FFF0-$FFFF`: not decoded as I/O, so vectors remain valid

This can free A11, A10, A9, and A8 from the GAL, but it costs mirrored I/O holes
inside the top 4 KiB. It also does not create extra output pins by itself. The
candidate source was a sketch only; the current active 6502 PLD source is
`src/firmware/IO/6502/6502Decoder.PLD`.

This map is less attractive for reclaiming every byte of high RAM, but more
interesting for reducing decode complexity and input-pin pressure.

## Best Future-Hardware Direction

For banking and more I/O chip-selects, the cleanest design is probably not to
make the GAL directly output every select and every bank bit. A better split is:

- GAL/CPLD decodes ROM, RAM, one I/O page/block, and one control-write strobe.
- External latch stores control bits:
  - ROM disabled
  - RAM bank A16-A18
  - optional future control bits
- External decoder turns A5-A7 plus the I/O-page enable into individual I/O
  chip-selects.

That approach frees GAL outputs currently spent on individual device selects,
makes bank state real hardware state instead of GAL pin state, and gives more
I/O chip-selects without spending one GAL macrocell per device.

## Required Software Changes

This map must land as a coordinated hardware/software change. It is not safe to
flash the low-I/O GAL alone because the current 6502 ROM image still uses RAM
starting at `$0200`.

Required paired changes:

- Move ROM loader RAM/BSS above the low-I/O page, likely starting at `$0300`.
- Keep the current `STAGE0.BIN` plus `SYSTEM.BIN` staged boot contract, but move
  the stage-zero and resident linker maps if the low-I/O page consumes any
  current RAM workspace.
- Have stage zero disable ROM through the low control window.
- Load the resident system into reclaimed high RAM.
- Move 6502 platform constants from `$FE20/$FE40/$FE60` to
  `$0220/$0240/$0260`.
- Move `MEMORY_FULL_RAM_CONTROL_ADDR_6502` from `$8003` to a low control address
  such as `$0203`.
- Update `docs/ABI.md` after the active map changes, including an ABI bump if any
  app-visible addresses move.

## Build Guardrails To Add

When this becomes active, the build should fail with actionable errors if:

- the ROM loader image or BSS overlaps `$0200-$02FF`
- the stage-1 loader overlaps the low-I/O page
- the stage-1 loader cannot fit below the resident-system load area
- the resident high-memory image overlaps vectors, call gates, command-line
  metadata, transient cache, or high BSS
- any 6502 app image exceeds the selected transient region

## Candidate GAL

The old candidate GAL sketch preserved the same physical pin usage as the current
`6502Decoder.PLD`, but changed the decode map
from high I/O at `$FE00-$FEFF` to low I/O at `$0200-$02FF`.
