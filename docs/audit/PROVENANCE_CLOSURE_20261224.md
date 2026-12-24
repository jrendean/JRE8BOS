# Remaining provenance closure, 2026-12-24

The owner authorized documented licensed replacements and retirement of unused
legacy code. The five current-source exceptions in the initial GPL scope are
closed through the dispositions below. This does not reconstruct unknown
historical download dates or grant rights to retired versions in Git history.
No authors were contacted and no historical license was invented.

| Material | Current disposition |
| --- | --- |
| Agfa font C/binary | Removed both copies from the current tree. Replaced with Alexey Frunze's 512_8 bold, released under the Unlicense, at `fb7ac0e226b5a285aa10cdd60e32e81133859cab`, remapped through its Unicode table to all 256 CP437 slots. Five absent symbols use documented transforms/original drawings; NUL stays blank. [Source, exact license and recipe](../../assets/fonts/README.md). |
| Emulator printable LCD table | Removed the unknown-origin table. The replacement extracts ASCII 32..126 from Adafruit's classic font at `2f0b8dfb1ac8f1d8efefe6eca3d9b04dd8df4cf3`, retaining its copyright/BSD-2-Clause notice and exact source. [Record](../../emulator/third_party/adafruit-font/README.md). Still representative, not the installed LCD CGROM. |
| Legacy `src/load/lcdtest.asm` | Removed the unused experiment and `z80_load` Make target, including its cleanup variables. Normal OS/ROM/apps use the existing shared HD44780 driver. The unlicensed busy-check adaptation is not retained in current source or a new archive; prior attribution/comparison stays in historical audit records. |
| VERA SD reference | Explicitly adopts the known, pinned `X16Community/x16-rom` `fat32/sdcard.s` at `fbe32a60704f555c0515fe8d3cb76857eb56d670` as the current behavioral reference, retaining its 2020 Frank van den Hoef credit and upstream BSD-2-Clause component policy. This is prospective sourcing/attribution of the existing C implementation, not recovery of its original import revision. No executable instructions change. |
| cc65 examples | Retain the already verified Bruce Reidenbach example revision and cc65 notice, plus the exact archive reconstruction. The unrecovered original download date/revision is historical metadata, not an outstanding permission claim. [Existing evidence](../completed/audit/RUNTIME_6502_PROVENANCE.md). |

## SD driver review and notice scope

The local driver is C with an injected register interface, local timeouts/status
mapping and separate native read helpers; the X16 reference is 6502 assembly.
The five originally noted points concern protocol behavior: R1 bit 7, bounded
response sampling, SDv2 CCS, fast-clock transition and explicit read sampling.
All are already compared in the [prior source review](../completed/audit/PROVENANCE_REVIEW.md).
They do not establish a verbatim source import. The current reference's published
[component policy](https://github.com/X16Community/x16-rom/blob/fbe32a60704f555c0515fe8d3cb76857eb56d670/LICENSE.md)
places `fat32/sdcard.s` outside its commercial/GPL/component exceptions and under
BSD-2-Clause; its source identifies Frank van den Hoef, 2020.

The exact upstream policy is retained in `assets/licenses/X16-LICENSE.md`.
`X16-BSD2.txt` supplies the standard BSD-2-Clause conditions with that source
credit; it is assembled notice text, not represented as an upstream file.
Project-authored C/platform work remains GPL-3.0-only and preserves these terms.
Original consulted revision remains unknown and is no longer treated as a
current-source permission blocker. Neither reference establishes the installed
VERA firmware identity or resolves deferred physical accuracy questions.

## Validation and handoff

[Current source/notice hashes](PROVENANCE_CLOSURE_FILES_20261224.csv) supplement,
without rewriting, the historical vendor/runtime manifest. The offline verifier
checks all retained notice identities and regenerates both font payloads exactly.
The new ROM font remains 2048 bytes and preserves the public character-code API;
all CP437 box/line slots are mapped. New shapes require visual acceptance after
programming the CPU ROMs. Updating an SD card alone cannot install this font.

Both CPU ROM builds and focused emulator presentation/device checks validate the
changed consumers. No unrelated suite is repeated for source comments/notices;
the final full suite follows the serial-loader work. Retained zlib/MIT/BSD,
Unlicense, cc65 and external toolchain terms remain applicable. This closure is
bounded to the identified current-source exceptions, not a legal guarantee for
unreviewed future dependencies or every possible external toolchain package.
