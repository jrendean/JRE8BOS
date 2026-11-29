# Memory Banking GAL Plan

Completed current-board data-banking plan, archived 2026-11-29. Both 6502 and
Z80 hardware/software integration are accepted. The design/prototype prose
below is retained as implementation history, not an instruction to rebuild it.
Current memory contracts are in [MEMORY_LAYOUT.md](../MEMORY_LAYOUT.md);
new performance/cache work is tracked in [NEXT_WORK.md](../NEXT_WORK.md).

## Status

- **Z80 complete and hardware-validated:** `Z80Decoder.PLD` revision 05 plus
  shared `JRE8MMU.PLD` revision 10 provide ROM reclaim and a `$4000-$7FFF` 16 KiB
  bank window. The CPLD is programmed over JTAG and all app-pool banks passed
  software write/verify tests.
- **6502 complete and hardware-validated:** the manufactured PCB's 6502 GAL/MMU
  uses `$FE00` control writes and the same `$4000-$7FFF` window.
  Resident transfers are bounce-buffered because that window overlaps transient
  code and the cc65 software stack.
- **Shared software complete for current data banking:** the resident OS owns
  app-bank allocation, object lifetime, and bounded object reads. `BANK.COM`
  owns raw diagnostics and direct VERA file-to-bank transfers.
- **Separate OS-workspace follow-up:** OS banks are already reserved, and the
  Z80 boot/mount sector uses the start of bank `$04`. Further filesystem caches
  or workspace relocation are separate measured work, not an unfinished part
  of this accepted app data-banking milestone.

## Design Direction

Keep the current CPU GALs as address/control decoders:

- 6502: `src/firmware/IO/6502/6502Decoder.PLD`
- Z80: `src/firmware/IO/Z80/Z80Decoder.PLD`

Move persistent memory-control state out of those GALs and into new
memory-management logic:

- `ROM_DISABLED`
- bank window enable
- RAM bank number
- later ROM/flash bank bits, if needed

Preferred implementation:

- `MEMCTL16`: one ATF1504AS-class CPLD that captures `ROM_DISABLED`, `BANK_EN`,
  and the 5-bit RAM bank number from CPU data writes, then selects fixed RAM
  versus the 16 KiB bank window and drives/masks SRAM high-address/decode
  signals.

Preferred draft source:

- Shared WinCUPL project source: `src/firmware/MMU/Common/JRE8MMU.PLD`

A single GAL22V10 is unlikely to be a good fit for both registered bank state and
the SRAM high-address mux at the same time. If the ATF1504AS pinout gets tight,
prefer a larger CPLD package before falling back to several 74-series latch/mux
packages.

## Why Not Put Banking In The Existing GALs

The existing CPU GALs do not have CPU data-bus inputs, so they cannot capture a
software-written bank number without rewiring. A GAL feedback latch is useful for
one bit such as `ROM_DISABLED`, but it does not scale well to a bank register.

For 512 KiB SRAM:

- A whole-64 KiB bank needs 3 high address bits, `A16-A18`.
- A 32 KiB window needs 4 bank bits.
- A 16 KiB window needs 5 bank bits.
- An 8 KiB window needs 6 bank bits.

A useful OS bank window also needs fixed RAM that does not move when the selected
bank changes. That means the hardware needs muxed SRAM high address lines or
separate fixed/window chip-select handling.

For a 16 KiB window, CPU `A0-A13` go straight to SRAM. The selected SRAM
`A14-A18` values are:

- fixed RAM region: derived from CPU `A14-A15`, with upper bank bits forced to
  the fixed base bank
- bank window: driven from the 5-bit RAM bank register

That is exactly the sort of conditional address selection the memory-management
CPLD should own.

## 6502 Plan

Current issue:

- Pin 19 is `ROM_DISABLED` feedback, so the old `/IO1` select is gone.
- Pin 15 is `RESET_N`, used only to clear the feedback latch.
- The GAL has no spare data inputs and no spare output macrocells.

Minimal-change target:

- Change pin 15 from `RESET_N` to an external `ROM_DISABLED` input.
- Change pin 19 from `ROM_DISABLED` feedback back to `/CS1`.
- Decode `/CS1` as the control/device slot that was lost, likely
  `$FE00-$FE1F`.
- Keep pins 18/17/16 as VIA2, ACIA, and VERA selects.
- Keep `/OE`, `/WE`, `/RAM`, and `/ROM` behavior otherwise close to the current
  GAL, except they use external `ROM_DISABLED` instead of internal feedback.

Memory-control CPLD:

- Add the ATF1504AS memory CPLD with CPU data inputs.
- Clock/set `ROM_DISABLED` from a write to the `/CS1` control register.
- Capture a 5-bit RAM bank number for the 16 KiB window.
- Capture a bank-window enable bit, unless the first diagnostic always maps the
  window.

Bank/window hardware:

- Let the memory CPLD receive the bank register state and the CPU address lines
  needed to identify the 16 KiB banked window.
- Let that CPLD drive or mux SRAM `A14-A18` and any RAM/ROM masking needed for
  the selected platform map.
- Prefer a 16 KiB conceptual window first, because it gives 32 selectable windows
  in 512 KiB SRAM while leaving enough fixed RAM for zero page, stack, resident
  code, and OS state.

74-series role:

- Do not plan on 74-series latches for bank state.
- 74-series buffers/transceivers may still be needed for normal bus loading, but
  bank state and bank-window selection should live in GAL/CPLD logic.

## Z80 Plan

Current issue:

- Pin 20 is `ROM_DISABLED` feedback.
- Pins 9-11 are spare inputs.
- `/IO5`, `/IO6`, and `/IO7` are spare decoded outputs.

Eventual target, after CPLD control is proven:

- Add external `ROM_DISABLED` state on one spare input, likely pin 9.
- Change pin 20 from `ROM_DISABLED` feedback to `/IO1` for the lost low I/O
  block at `$00-$1F`.
- Keep `/IO2` through `/IO7` decoded as they are now.
- Keep the ROM/RAM select behavior and `/RAM_WE` behavior otherwise close to
  the current GAL, except the selects are named `/GAL_ROM_SEL` and
  `/GAL_RAM_SEL` because they feed the memory CPLD, and they use the external
  `ROM_DISABLED` input.

Memory-control CPLD:

- Use `/IO1` plus `/WR` or an existing spare decoded I/O output plus `/WR` to
  clock memory-control writes into the ATF1504AS memory CPLD.
- Capture `ROM_DISABLED`, `BANK_EN`, and the 5-bit RAM bank number in that CPLD.

Bank/window hardware:

- As with 6502, use the memory-control CPLD outputs as state.
- Use the memory CPLD for SRAM high-address selection.

74-series role:

- Do not plan on 74-series latches for bank state.
- The Z80 has enough spare decode capacity that the control-write strobe should
  be easy to route into the memory-control CPLD.

## Wiring Integration

The memory CPLD source is `src/firmware/MMU/Common/JRE8MMU.PLD`. It is common across 6502 and
Z80 if the CPU-local GALs provide the same abstract signals:

- `GAL_RAM_SEL_N`: active-low CPU-visible RAM region select from the CPU GAL
- `GAL_ROM_SEL_N`: active-low CPU-visible ROM region select from the CPU GAL
- `MEMCTL_CS_N`: active-low memory-control register select
- `MEMCTL_WR_N`: active-low write strobe that rises at the end of the write
- `RESET_N`
- CPU `A14` and `A15`
- CPU data bits `D0-D6`

The PLCC44-to-DIP40 adapter currently being used skips PLCC pins 1, 12, 23, and
34, mapping DIP pins 1-40 to the remaining PLCC pins 2-44 in order. Check
`ATF1504AS_PROGRAMMING.md` before wiring. The `*MMU.PLD` revision 10 sources avoid
logic signals on skipped adapter pins. PLCC pin 23 is still a skipped VCC pin on
the adapter, so use this only as a prototype convenience; a real PLCC44 socket
PCB should connect all CPLD power and ground pins.

The current CPLD draft maps the banked window at CPU `$4000-$7FFF`:

- `BANK_WINDOW = !GAL_RAM_SEL_N & BANK_EN & !A15 & A14`

Revision 10 is the PCB-1 banking build. D0 sets `ROM_DISABLED`, D1-D5 select
the 16 KiB SRAM bank, and D6 explicitly enables the bank window. Revision 10
keeps the verified A14/A15 mapping from revision 09: PLCC4/DIP3 is CPU A14 and
PLCC5/DIP4 is CPU A15. If the CPLD sees those inputs reversed, the intended
`$4000-$7FFF` bank window becomes `$8000-$BFFF` and can page out the resident
Z80 system immediately.

That expression deliberately requires the CPU-local decode to say the window is
RAM. On Z80 this means the window does not become banked while reset ROM is still
selected at `$0000-$7FFF`; it becomes active after ROM reclaim makes the range
RAM.

Naming convention:

- `GAL_*_SEL_N` signals are CPLD inputs from the CPU-local GAL decode.
- `*_CE_N` signals are CPLD outputs to the actual memory chip-enable pins.
- Do not route `GAL_RAM_SEL_N` or `GAL_ROM_SEL_N` directly to memory chips.
- Do not route CPU GAL memory-select outputs directly to the memory chips when
  the CPLD is installed; they must feed only the CPLD inputs.

### Prototype Adapter Wiring

These are the adapter DIP pins for the `*MMU.PLD` revision 10 sources. Use this table
for temporary wiring through the PLCC44-to-DIP40 adapter, not as the final PCB
pinout.

```text
CPLD signal    DIP pin  Connects to
-------------  -------  --------------------------------------------
VCC              2      +5 V CPLD supply
VCC             13      +5 V CPLD supply
VCC             31      +5 V CPLD supply
GND              9      Ground
GND             20      Ground
GND             27      Ground
GND             38      Ground
RESET_N         33      System reset, active low
GAL_RAM_SEL_N    1      CPU GAL RAM select output
GAL_ROM_SEL_N   37      CPU GAL ROM select output
MEMCTL_WR_N     39      CPU write strobe for memory-control writes
MEMCTL_CS_N     40      CPU GAL memory-control register select
A14              3      CPU A14, verified mapping
A15              4      CPU A15, verified mapping
D0               5      CPU D0, set ROM_DISABLED
D1               7      CPU D1, RAM bank bit 0
D2               8      CPU D2, RAM bank bit 1
D3              10      CPU D3, RAM bank bit 2
D4              35      CPU D4, RAM bank bit 3
D5              12      CPU D5, RAM bank bit 4
D6              14      CPU D6, BANK_EN
ROM_DISABLED    15      Back to CPU GAL external ROM-disabled input
SRAM_A14        16      SRAM A14
SRAM_A15        17      SRAM A15
SRAM_A16        18      SRAM A16
SRAM_A17        19      SRAM A17
SRAM_A18        21      SRAM A18
SRAM_CE_N       22      SRAM /CE
ROM_CE_N        23      ROM /CE
BANK_WINDOW     24      Optional debug output; may be left NC on PCB 1
BANK_EN         25      Optional debug output; may be left NC on PCB 1
RAMB0           26      Optional debug output; may be left NC on PCB 1
RAMB1           28      Optional debug output; may be left NC on PCB 1
RAMB2           30      Optional debug output; may be left NC on PCB 1
RAMB3           36      Optional debug output; may be left NC on PCB 1
RAMB4           32      Optional debug output; may be left NC on PCB 1
```

JTAG pins through the adapter:

```text
JTAG signal  PLCC pin  DIP pin
-----------  --------  -------
TDI              7        6
TMS             13       11
TCK             32       29
TDO             38       34
```

### 6502 Wiring Shape

The current 6502 GAL has to change before it can work with the memory CPLD:

- GAL pin 15 changes from `RESET_N` input to external `ROM_DISABLED` input from
  the CPLD.
- GAL pin 19 changes from internal `ROM_DISABLED` feedback output back to a
  recovered `/CS1` or `/MEMCTL_CS_N` select.
- The CPLD receives current GAL `/RAM` as `GAL_RAM_SEL_N`.
- The CPLD receives current GAL `/ROM` as `GAL_ROM_SEL_N`.
- The CPLD receives current GAL `/WE` as `MEMCTL_WR_N`.
- The CPLD receives recovered `/CS1` as `MEMCTL_CS_N`.
- The CPU data bus `D0-D6` wires to the CPLD.
- The CPLD `ROM_DISABLED` output wires back to the 6502 GAL pin 15.

This preserves the current device selects on pins 18, 17, and 16 for VIA2, ACIA,
and VERA while regaining the lost control select.

The first likely 6502 memory-control address is `$FE00-$FE1F`, using the
recovered select ahead of the existing `$FE20-$FE7F` device slots. Software can
then move the ROM-disable write away from `$8003` after the GAL and constants are
updated.

### Z80 Wiring Shape

The Z80 GAL also changes, but less painfully:

- Use GAL pin 9 as external `ROM_DISABLED` from the CPLD.
- Change GAL pin 20 from internal `ROM_DISABLED` feedback output to `/IO1` for
  the `$00-$1F` control block.
- Restore GAL pin 16 as `/IO5`.
- The CPLD receives Z80 GAL pin 22 `/GAL_RAM_SEL` as `GAL_RAM_SEL_N`
  (formerly named `/RAM_CE` before the CPLD direction was made explicit).
- The CPLD receives Z80 GAL pin 23 `/GAL_ROM_SEL` as `GAL_ROM_SEL_N`
  (formerly named `/ROM_CE` before the CPLD direction was made explicit).
- The CPLD receives Z80 `/WR` as `MEMCTL_WR_N`.
- The CPLD receives GAL pin 20 `/IO1` as `MEMCTL_CS_N`.
- The CPU data bus `D0-D6` wires to the CPLD.
- The CPLD `ROM_DISABLED` output wires back to Z80 GAL pin 9.

This keeps `/IO2` through `/IO7` available for UART, GPIO/LCD/adapter, VERA, and
spare decoded I/O blocks.

For the adapter prototype, wire the Z80 system to the memory CPLD like this:

```text
CPLD DIP  CPLD signal    Z80-side connection
--------  -------------  -------------------------------------------
 1        GAL_RAM_SEL_N  Z80 GAL pin 22, /GAL_RAM_SEL
37        GAL_ROM_SEL_N  Z80 GAL pin 23, /GAL_ROM_SEL
39        MEMCTL_WR_N    Z80 /WR
40        MEMCTL_CS_N    Z80 GAL pin 20, /IO1 memory-control select
33        RESET_N        Z80 RESET_N
 3        A14            Z80 A14, verified mapping
 4        A15            Z80 A15, verified mapping
 5        D0             Z80 D0
 7        D1             Z80 D1
 8        D2             Z80 D2
10        D3             Z80 D3
35        D4             Z80 D4
12        D5             Z80 D5
14        D6             Z80 D6
15        ROM_DISABLED   Z80 GAL pin 9
16        SRAM_A14       SRAM A14
17        SRAM_A15       SRAM A15
18        SRAM_A16       SRAM A16
19        SRAM_A17       SRAM A17
21        SRAM_A18       SRAM A18
22        SRAM_CE_N      SRAM /CE
23        ROM_CE_N       ROM /CE
```

Power and ground for the adapter prototype:

```text
CPLD DIP  Signal
--------  ------
 2        VCC
13        VCC
31        VCC
 9        GND
20        GND
27        GND
38        GND
```

Optional CPLD debug/probe outputs:

```text
CPLD DIP  CPLD signal
--------  -----------
24        BANK_WINDOW
25        BANK_EN
26        RAMB0
28        RAMB1
30        RAMB2
36        RAMB3
32        RAMB4
```

The integrated Z80 path uses `Z80Decoder.PLD` revision 05 and `JRE8MMU.PLD`
revision 10. With that pair, writes to port `$00-$1F` assert the
memory-control select on GAL pin 20. Writing `0x01` to port `0` sets the CPLD's
`ROM_DISABLED` output, which feeds Z80 GAL pin 9 and reclaims ROM. Writing a
bank-control byte with D0=1, D1-D5 set to the bank number, and D6=1 enables the
16 KiB bank window. Writing D0=1 and D6=0 disables the bank window while keeping
ROM reclaimed.
The matching `BANK.COM` bring-up build keeps `bank diag` read-only and defaults
to app banks `$08-$1F`, skipping fixed-image banks `$00-$03` and OS-reserved
banks `$04-$07`.
It selects each requested logical bank and reads from the window without writing.
The explicit `bank write` command performs a one-byte write/read/restore probe.
The stronger `bank verify` command writes unique signatures at multiple offsets
across each requested bank, verifies all of them, then restores the original
bytes. Use `bank verify $04 $1C` to test banks `$04-$1F`.

After PCB-1 validation, the resident OS owns normal app-facing bank allocation
and object access through the generic `memory_control` API:

- `memory_bank_get_info`: reports support, window base/size, bank count, and the
  first safe user bank.
- `memory_bank_alloc`, `memory_bank_free`, and `memory_bank_is_allocated`: track
  an OS-owned allocation bitmap for the app bank pool.
- `memory_bank_object_register`, `memory_bank_object_get`, and
  `memory_bank_object_release`: track a small volatile software catalog of
  banked objects loaded into allocated app banks.
- `memory_bank_object_read`: copy catalog-object bytes into an app buffer with a
  file-read-like byte count while keeping physical bank translation inside the
  resident OS.

ABI `0x0027` deliberately removed raw select, byte, and raw-read vectors from
`SYSTEM.BIN`. `BANK.COM` retains platform-local Z80 and 6502 helpers for those hardware
diagnostics. ABI `0x0028` adds the safe C `mem_bank_file_read` vector; ABI
`0x0029`, `0x002A`, and `0x002B` subsequently remove resident append,
replacement-file, and zero-length creation vectors. The resident OS validates
the app-bank range, maps only for
the direct file transfer,
and restores flat mode before returning. The Z80 VERA SD payload loop remains
private assembly behind that C service. On 6502, the resident service reads into
fixed RAM and copies through a short assembly mapping primitive so no C stack or
transient code is accessed while the window is enabled. The resident shell also
restores flat mode after every transient app exits.

The first software policy keeps the already-validated hardware map but reserves
some banks:

```text
Bank range  Policy
----------  --------------------------------------------------------
$00-$03     fixed 64 KiB image overlap; not app scratch
$04-$07     reserved for resident OS services
$08-$1F     app-accessible extended RAM pool
```

The app-facing OS bank vectors reject reserved banks. `BANK.COM` defaults to the
app pool, so `bank test` and `bank verify` test `$08-$1F` unless an explicit
range is supplied.
`BANK POOL`, `BANK ALLOC`, and `BANK FREE <bank>` exercise resident allocation.
This is software-only state; it does not change CPLD pinout or GAL equations and
it does not clear bank contents. Banks owned by a loaded catalog object are
released only through `BANK RELEASE <id>`, preventing stale object references.
`BANK LOAD <file>` without an explicit bank now allocates banks and registers a
volatile object id. `BANK LIST` and `BANK RELEASE <id>` inspect and release that
catalog state. This is also software-only state; it does not change CPLD pinout
or GAL equations.
`BANK ODUMP <id> [offset] [len]` validates object-relative block reads through
the catalog. It is a software/API test, not a new hardware requirement.
`BANK.COM` owns raw bank inspection. Safe direct file-to-bank loading is the
resident C `mem_bank_file_read` service; its Z80 backend maps a bank only while
a VERA SD file read transfers data into the bank window, avoiding an intermediate
buffer and copy. Normal apps use allocated catalog objects and the resident
object-read API instead.
The allocator bitmap and
volatile object catalog remain resident OS state because the mapping helpers
needed to page that small metadata cost more Z80 system space than they save.
This does not require CPLD or GAL pinout changes.

`JRE8MMU.PLD` revision 10 derives the CPLD register clock from both
`MEMCTL_CS_N` and `MEMCTL_WR_N`, so the memory-control registers only clock on a
selected write. Before connecting CPLD SRAM address/chip-enable outputs, wire or
pull the data inputs `D1-D6` to defined levels; revision 10 loads bank bits and
the window-enable bit on the selected write along with `D0`.

Do not tie GAL and CPLD outputs together. If the existing Z80 PCB connects GAL
pin 22 directly to SRAM `/CE` or GAL pin 23 directly to ROM `/CE`, then the
prototype needs an interposer, lifted memory/GAL pins, or trace cuts so:

- GAL `/GAL_RAM_SEL` and `/GAL_ROM_SEL` feed only the CPLD `GAL_RAM_SEL_N` and
  `GAL_ROM_SEL_N` inputs.
- CPLD `SRAM_CE_N` and `ROM_CE_N` drive the actual memory chip-enable pins.
- SRAM `A14` and `A15` are disconnected from the raw CPU address bus and driven
  by the CPLD, along with new SRAM `A16-A18`.

If a PCB accidentally swaps this direction and routes the memory chips to the
CPLD `GAL_*_SEL_N` pins while routing the GAL outputs to the CPLD `*_CE_N`
pins, a CPLD-only fix is not generally possible. The blocker is SRAM: in the
revision-10 adapter pinout, `GAL_RAM_SEL_N` is PLCC pin 2 / DIP pin 1, which
the ATF1504AS fitter treats as a dedicated input (`MC0`) rather than an
output-capable macrocell. That pin cannot be reprogrammed to drive SRAM `/CE`.
`GAL_ROM_SEL_N` on PLCC pin 41 is an I/O macrocell, so a ROM-only inversion of
direction may be possible in a special rescue build, but it does not fix SRAM
and it would leave the board with two different conventions.

### Different PLD Code By Platform

The memory CPLD should stay common if the CPU GALs provide the abstract signals
above. The CPU-local GALs will be platform-specific:

- 6502 GAL: memory-mapped I/O decode, PHI2-qualified `/WE` and `/OE`, recovered
  control select, and external `ROM_DISABLED` input.
- Z80 GAL: I/O-port decode, `/MREQ` memory selects, recovered `/IO1`, and
  external `ROM_DISABLED` input from the memory CPLD.

If the CPU GALs cannot provide identical `GAL_RAM_SEL_N`, `GAL_ROM_SEL_N`,
`MEMCTL_CS_N`, and `MEMCTL_WR_N` semantics, then either the memory CPLD code
needs platform straps/equations or separate 6502/Z80 CPLD builds. The preferred
path is to keep platform differences in the CPU GALs and keep the `*MMU.PLD`
sources shared apart from their project names.

## Recommended First Prototype

Build the first prototype as one ATF1504AS-class memory CPLD:

- Captures data bits on a decoded write.
- Bit 0: `ROM_DISABLED`.
- Bits 1-5: RAM bank number for the 16 KiB window.
- Optional bit 6: bank window enable.
- Chooses SRAM `A14-A18` for fixed RAM versus the 16 KiB banked window.
- Applies platform-specific ROM/RAM overlay rules.
- CPU GALs only provide CPU-local decode and optional write strobes.

This regains the low/control I/O select on both systems and avoids spending one
existing GAL output per bank bit. It also keeps the software-facing model common:
one memory-control register layout, with platform-specific physical decode hidden
behind the OS memory-control API.

If the CPLD path fails because of fitter/tooling/pinout issues, revisit the
hardware split deliberately rather than keeping parallel draft PLDs in this
folder.
