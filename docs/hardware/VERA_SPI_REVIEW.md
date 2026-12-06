# VERA SPI register and emulator review

Reviewed 2026-11-23 while implementing emulator boot. Installed VERA module and
FPGA revision still need identification; no guest code is changed by this review.

2026-11-28 hardware observation: the user reports version bytes `56 30 9C 01`
(numeric major/minor/build 48/156/1). The nonzero minor differs from inspected
upstream 48.0.1. Repeat reads and exact flashed-image identity remain open; do
not assume the original rev4-clean source is the installed image or silently
change guest SPI constants. See the hardware notes for the retained raw report.

## Module creator's repository

Purchase provenance: the user bought the module from
[Wavicle's Tindie listing](https://www.tindie.com/products/wavicle/vera-8-bit-video-card/).
The [hardware notes](../wiring/complete/VERA_WIRING_PLAN.md) record the purchase,
supplemental seller listing, and the existing `UTILS\VERA PSG STATUS` firmware
check. Tindie itself was unavailable during review; the seller's Lectronz listing
advertises X16-enhanced features. Consequently, identical old-source files do
not establish that this unit was shipped with that old firmware. Identify the
actual installed version before narrowing the emulator profile.

The user identified [jburks/vera-module](https://github.com/jburks/vera-module)
as the source for the module in this system. Use it as the preferred module
reference, rather than assuming the X16-specific fork is the installed design.
Its default branch is `rev4-clean`, reviewed at commit
`65bd5378df14f63354c74bbf189820299debd834`.

Comparing Git blob IDs with the previously inspected `fvdhoef/vera-module`
`rev4` tree (`fa40dbee9c47cd890a127288e84916c81cb00147`) found **101 matching
files under `fpga/source/` and `doc/`, with no added, removed or changed files**
in those paths. In particular, the creator's
[top.v register decoder](https://github.com/jburks/vera-module/blob/65bd5378df14f63354c74bbf189820299debd834/fpga/source/top.v)
and [spictrl.v](https://github.com/jburks/vera-module/blob/65bd5378df14f63354c74bbf189820299debd834/fpga/source/spi/spictrl.v)
match that original design. They confirm Select `$01`, Slow Clock `$02`,
Auto-TX `$04`, BUSY `$80`, the 25 MHz FPGA input, and 32-way slow divider.
Thus this repository's default branch does not explain the guest driver's
different constants, and the emulator's present register bit layout agrees
with the module-specific reference.

The creator's `rev4`, `r47`, and `release_version` branches also assign these
same three SPI control bits. Other branches exist, including an older `master`
with a different register-bus architecture. A repository URL alone does not
identify the FPGA image flashed onto the physical module. Capture the module
revision and firmware/build identifier or bitstream hash when hardware access
returns. Until then, this pinned `rev4-clean` baseline remains provisional;
bus synchronization, reset and exact timing still require validation.

| Module-reference file | SHA-256 |
| --- | --- |
| `fpga/source/top.v` | `b8e6865a652ec87faa491ce617ec921aa525d10395ad71cd04b44cb7d81a6e83` |
| `fpga/source/spi/spictrl.v` | `80f011a79c6eda363b6b142ec4aaae96ec69be956998186c2718a01ad22bd914` |

These are audit references; no FPGA source or binary has been imported into
the emulator build. No guest constants change as part of this documentation.

## SPI comparison

Both the original [VERA rev4 top-level RTL](https://github.com/fvdhoef/vera-module/blob/rev4/fpga/source/top.v)
and the inspected [current X16 SPI emulator](https://github.com/X16Community/x16-emulator/blob/15ebcbbf4529117a1101a783e6146b5b0dca7995/src/vera_spi.c)
assign Select to bit 0 and Auto-TX to bit 2 (`$04`). The RTL assigns Slow Clock
to bit 1 (`$02`); BUSY reads on bit 7. The X16 emulator has no modeled slow-clock
control and uses a fixed 12.5 MHz clock with a conservative ten-clock byte delay.
Its comment explicitly describes that deadline as an approximation/guard band.

The current guest `src/drivers/driver_vera_sd.c` instead defines Auto-TX as
`$20` and Slow Clock as `$10`. This is a suspected driver bug or undocumented
module-version difference, not evidence that X16's register definitions are
wrong. The guest normally reads blocks with Auto-TX disabled; successful reads
cannot validate that bit. Cards that tolerate faster initialization can hide
an ineffective Slow Clock bit. Confirm the installed image before changing
guest constants, and then validate initialization and all explicit/Auto-TX paths
on both CPUs. Keep this issue visible during hardware acceptance.

The JRE8BOS emulator now uses the documented bit 0/1/2 layout. Its initial SPI
deadlines are conservative 800 ns fast / 25,600 ns slow; they are **not verified
hardware timings**. The [original SPI RTL](https://github.com/fvdhoef/vera-module/blob/rev4/fpga/source/spi/spictrl.v)
shows a 32-way slow divider and eight serial bits, but CPU/FPGA synchronization
and divider phase must also be modeled before exact timing claims.

The same unmodified guest ROM/stage/system still boot with these definitions.
That is functional boot evidence and does not resolve the driver discrepancy.

## Reuse assessment

X16 models an SD command stream behind VERA SPI; it is not inherently a
host-filesystem shortcut. Its [SD model](https://github.com/X16Community/x16-emulator/blob/15ebcbbf4529117a1101a783e6146b5b0dca7995/src/sdcard.c)
includes single/multi-block reads and single-block writes, with established X16
integration. The inspected code also simplifies CRC, unsupported-command
responses, and programming timing. Global device state and host file/SDL
dependencies need adaptation for independent machine instances and overlays.
It is a useful reference/reuse candidate, not proof of JRE8BOS accuracy.

The current independent SD model is a tested initial subset: initialization,
R1/R3/R7, CSD/CID, single-block reads/writes, multi-block write framing, CRC and
volatile write overlays. Multi-block reads, SDSC addressing, full card command
coverage, realistic capacity constraints and measured busy timing remain gaps.
No X16 source has been imported. Compare each component by supported behavior
and independent tests before deciding whether importing/adapting it reduces
the remaining work. Initial independent snapshot rendering and sample-level
PSG/PCM are now implemented. Audio volume tables/rules are translated from the
pinned module RTL with MIT notices in `emulator/third_party/vera-reference/`.
An X16 renderer/audio import remains an option if its accuracy and maintained
coverage justify replacing these models after the installed firmware is known.
