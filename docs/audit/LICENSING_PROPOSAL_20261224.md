# GPLv3 licensing decision

Approved 2026-12-24, following the [provenance handoff](PROVENANCE_PENDING.md).
The owner selected **GNU GPL version 3 only** (`GPL-3.0-only`) after reviewing
MIT, Apache-2.0 and GPLv3 tradeoffs, then approved root/subfolder notices instead
of bulk source headers. This decision completes work item 1.

[LICENSE](../../LICENSE) contains the unmodified GNU license text.
[COPYRIGHT](../../COPYRIGHT.md) defines the operative scope: copyright (c) 2026
JR Endean for project-authored portions, retaining third-party terms and explicit
unresolved-source exceptions. The root README links both records. Later GPL
versions are not automatically included in this selection.

GPLv3 permits commercial distribution and private changes. Conveying covered
works requires compliance with its applicable notice, licensing and corresponding-
source obligations. It does not require submitting changes upstream. This policy
licenses project-authored portions; it does not establish missing third-party
rights or clear every combined binary for redistribution.

## Retained terms and exceptions

Existing CPU-core zlib, VERA MIT, CPU-vector MIT and cc65 notices remain intact.
The [toolchain inventory](TOOLCHAIN_RUNTIME_NOTICES_20261224.md) records linked
external helpers, z88dk's default Clarified Artistic terms and separately credited
SDCC preambles. Preserve applicable component terms and attribution.

The [default palette](PALETTE_PROVENANCE_20261224.md) is sourced from byte-identical
pinned MIT VERA data. Its retained notice does not resolve the separate font.
Five files remain outside the blanket project grant:

| File | Unresolved fact |
| --- | --- |
| `src/drivers/agfa_font_code437.c` | Original font author/terms |
| `src/drivers/font_code437_8x8.bin` | Identical source font, same missing terms |
| `emulator/src/devices/lcd.c` | Printable glyph table origin/terms |
| `src/load/lcdtest.asm` | Exact permission for credited busy-check adaptation |
| `src/drivers/driver_vera_sd.c` | Original X16 reference/adaptation history |

Existing credits remain. [Closure conditions](PROVENANCE_PENDING.md) require
external evidence or separately reviewed replacements; neither GPL selection
nor a matching hash supplies missing permission. No upstream contact is authorized.

## Notice placement and validation

Root LICENSE/COPYRIGHT plus README scope and retained component/subfolder notices
are the approved approach. Individual headers are optional; no bulk headers,
numbered-BASIC edits or binary sidecars are required by this decision. Files
copied separately should carry the applicable notices and license texts.

The read-only inventory and tested dry-run source-header helper remain optional
maintenance tools, not an unfinished milestone. No REUSE-compliance claim is made.
Tool-generated reports and imported/reference data retain their applicable terms.

Validation checks canonical GPL text identity, local documentation links and
pinned provenance payloads/notices. These metadata changes do not alter executable
instructions, assets or staged firmware bytes and do not restart unrelated
software or physical acceptance. The local capacity handoff includes the current
project scope and retained notices without claiming full redistribution clearance.
