# VERA SPI register and emulator review

## Installed-mask resolution, 2026-12-23

Two CRC-verified observations on the installed R48.156.1 module confirm slow
clock bit `02` and Auto-TX bit `04`; requests `10` and `20` read back zero.
[Retained hardware fixture and method](VERA_COMPATIBILITY.md#installed-target-acceptance-2026-12-23).
This resolves the earlier register-mask question. The shared guest driver now
uses `02/04`, matching both the observed module and the existing emulator.
No emulator workaround for the old guest constants is added.

Both cards have since been updated and booted. On-card CRC32 now matches the
staged STAGE0.BIN, SYSTEM.BIN and SD.COM on each CPU, and repeated utility file
reads/DIR work. Retained identities: `emulator/tests/vera/installed-sdk-files.json`.
The separate Z80 FX read-event observation does not establish SPI Auto-TX
read-event timing; that physical behavior remains unmeasured. The shipped
SDK continues to use explicit SPI payload transfers.

The real portable guest driver is tested against the production VERA/card
model for SDHC slow initialization, explicit and Auto-TX reads, overlay writes
and unchanged base bytes. Established SDSC byte-addressed framing is checked
separately; the existing guest policy still rejects an SDv2 OCR without CCS.
The error/timeout fixture also passes. Both actual CPU guests boot the updated
STAGE0/SYSTEM using their pre-change ROMs, run the compatibility app twice and
complete DIR with unchanged base images. New 6502/Z80 STAGE0, SYSTEM and SD.COM
are staged under `output/sd/`; physical boot acceptance of those files remains
pending. No assembly or OS ABI change is introduced.

Targeted logs: `output/logs/emulator-sd-mask-{bridge,errors}.log`,
`output/logs/vera-sd-mask-guests.log`, and portable compiler logs named
`output/logs/vera-sd-mask-gcc-*`. The native driver/card fixture is CTest
`sd_driver_bridge`; timeout checks are `sd_driver_errors`.

## Firmware identity investigation, 2026-12-23

All 32 public branch tips of `jburks/vera-module` were fetched into an ignored
local mirror and inspected, together with 99 recorded revisions changing
`fpga/source/top.v`. [Complete branch/commit/blob inventory](VERA_BRANCH_VERSION_AUDIT.csv).
The reported bytes remain `56 30 9C 01` (signature V, then 48/156/1).
No inspected version-return expression explicitly supplies minor 156/0x9C.

| Branch | Source-defined version | Pinned branch tip |
| --- | --- | --- |
| r47_p1 | 48.0.1 | `9e05b13db19a6ffa143d12c4458c8ce7c531bfeb` |
| r47 | 47.0.0 | `1735b71038cc67b2ac79eec0381e9a7addba2899` |
| fast-writes | 0.3.3 | `6e49855244edb3c8abb511dc7ebdfccd28531b21` |
| fx | 0.3.1 | `4ddb2e0f789f576322af19c2608f324b6d9b40a6` |
| release_version | 0.1.1 | `cb0302fe3b0a907e1fd35a04619e7e444041e108` |

The remaining 27 tips lack this explicit V/version readback block in `top.v`.
In [r47_p1 top.v](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/fpga/source/top.v#L1),
VERSION_MAJOR/MINOR/BUILD are literal 48/0/1. Commit
[`24223b2`](https://github.com/jburks/vera-module/commit/24223b249b634766bbf4af60794ed2985d35f30d)
manually changes 47.1.1 to 48.0.1. The version is not a compiled-output checksum
or a generated Git identifier. Rebuilding a fixed source does not turn minor
0 into 156. Matching these three bytes would not establish binary identity.
The current Radiant project identifies schema 4.2 and directly includes top.v.

`r47_p1` is a candidate, not an identified installed image: its minor differs.
The first physical flash capture now independently corroborates 48.156.1:
the image header literally contains `VERA R48.156.1`, `Lattice`, `DiamondNG`,
`Part: iCE40UP5K-SG48` and `Date: Jun 15 2025 14:07:`. A register-read issue
therefore does not explain away the version discrepancy. The exact source
revision remains unidentified; the emulator baseline is unchanged.

### Read-only flash backup is feasible

The same revision's [rev4 schematic](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/pcb/rev4/vera-module-rev4.sch)
labels JP1 **Flash enable**. Its SPI multiplexing gates route the shared SPI
interface to configuration flash instead of the SD card when selected. U7 is
identified as W25Q16JVSNIQ. This supports a host-CPU utility that reads flash
and streams a backup to the PC over serial while JP1 selects flash; normal SD
access must resume only after restoring the jumper. Actual board revision and
jumper identity must be checked before hardware use. A logic analyzer is not
required for this normal readback path.

An alternative is the repository's external USB programmer. Its
[programmer_tool/main.c](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/programmer/programmer_tool/main.c)
implements `-D` flash dump with optional start/size. The dump path calls flash
detection and reads, without erase/program operations; `usb.c` requires its
specific USB programmer, so it cannot be used directly on the boards' UART
ports. No programmer command or flash operation was executed during this audit.

A backup contains FPGA configuration data. Compare the selected boot image,
accounting for any image table/padding, with known prebuilt bitstreams first.
Rebuilding a candidate for byte comparison may help later, but differing FPGA
tool versions, settings or place-and-route results can prevent identical output
from equivalent RTL. Flash backup alone does not recover the original Verilog.
The [VERADUMP application and PC receiver](VERA_FLASH_BACKUP.md) now provide
that read-only backup path, with checksum-verified serial transfer. On
2026-12-23 the user completed a 4 KiB capture on COM3, with JEDEC `EF4015`
and a reported capacity of 2 MiB. Its independently checked SHA-256 is
`667A0C857BECA8B3BB969BC3A8B8AD51CE2FE237BFE88D0554E5A7049BAB989B`.
A second independent 4 KiB capture matches the first, including independently
checked SHA-256 and the receiver's comparison result. The full 2 MiB backup
also completed, with independently recomputed CRC32 `6788F51F` and SHA-256
`9AF2DFC437A68E3EFAA1DC71A1EAE8302D00401C353D8FAB2C9AE855E891275F`;
its first 4 KiB match both short captures. No erase, update or reconfiguration
was needed. See the backup guide for the evidence and remaining checks.

All referenced upstream files remain in the ignored research mirror; no HDL,
programmer implementation or firmware binary is imported into the emulator.
Only this audit and its branch inventory are retained in the project.

## Earlier review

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
