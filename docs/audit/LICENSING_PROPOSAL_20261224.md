# Project licensing and copyright proposal

**Draft for owner selection, 2026-12-24. No license is granted by this draft.**
This is work item 1, following the [provenance handoff](PROVENANCE_PENDING.md).

Recommended policy: MIT for independently authored JRE8BOS source, scripts,
tests and documentation, with `Copyright (c) 2026 JR Endean` on those portions.
Local Git history begins 2026-06-04 and records JR Endean as its sole author;
this supports the proposed name/year, not ownership of imported material.
Preserve every existing third-party credit and apply the explicit exceptions
below. The owner must select the outbound policy before bulk headers are applied.

MIT is a short permissive option allowing reuse, modification and commercial
distribution while requiring retention of its notice. It does not require
downstream modifications to remain open. See the [OSI MIT text](https://opensource.org/license/mit).
If reciprocal publication of distributed changes is wanted instead, select a
copyleft policy explicitly; do not infer that preference from public Git hosting.
[GitHub's licensing guide](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository)
explains why an unlicensed public repository is not itself an open-source grant.

The existing zlib/VERA MIT/CPU-vector MIT and cc65 terms do not become MIT merely
because the root policy changes. The [linked toolchain notice inventory](TOOLCHAIN_RUNTIME_NOTICES_20261224.md)
also records z88dk's default Clarified Artistic terms and the separately credited
SDCC preambles. Retain the applicable runtime/package notices. Choosing MIT for
project-authored source is distinct from declaring every combined binary clear
of all third-party obligations or unknown-origin assets.

## Concrete scope and header form

Owner follow-up asks for the tradeoffs before choosing; this is **not approval**
to apply a policy. MIT favors simple reuse and permits closed-source commercial
forks, without an explicit patent grant. [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0)
also permits closed forks, adds an express contributor patent grant and requires
more notice/change tracking. [GPL-3.0](https://choosealicense.com/licenses/gpl-3.0/)
requires corresponding source and GPL terms for distributed covered derivatives;
it permits commercial sales and private modifications, and does not require an
upstream contribution. `-or-later` allows recipients to choose later GPL versions.
Recommend MIT for straightforward hobby/port reuse; choose GPL if keeping
distributed derivatives open is the priority, or Apache for explicit patent terms.

The read-only `scripts/audit_licenses.ps1` inventories tracked/new nonignored
files and records their hashes and proposed handling. Its initial run identifies
860 source-header candidates, 35 BASIC data/example files needing metadata
without changing line numbers, 490 other project document/data candidates,
21 existing third-party records, 23 tool-generated artifacts and five
unresolved/mixed files (including both copies of the same Agfa font).
Counts can change as this
proposal and its evidence are added. Candidate classification is a review aid,
not an automatic assertion of copyright.

Proposed C header (a preview, not an active grant):

```c
/* Copyright (c) 2026 JR Endean
 * SPDX-License-Identifier: MIT
 */
```

Use the corresponding semicolon/hash/REM form for assembly, shell/PowerShell,
linker/build files and batch scripts. Keep shebangs and encoding markers first,
and `@echo off` before batch comments. Keep existing attribution intact. Source
headers apply only to independently authored portions; derived VERA files keep
their Frank van den Hoef/mooinglemur attribution and upstream MIT notice.

Use adjacent or central metadata for JSON, CSV evidence, binaries and numbered
BASIC, whose bytes/syntax must remain intact. Preserve pinned vendors, runtime
examples, vector payloads and generated vendor outputs byte-for-byte. See the
[REUSE comment/sidecar guidance](https://reuse.software/spec-3.3/) for the method;
this proposal does not claim that the repository already passes REUSE checks.

The palette source is now resolved: [all 512 bytes match pinned MIT VERA data](PALETTE_PROVENANCE_20261224.md).
Preserve Frank van den Hoef's copyright/notice for that data and the driver's
derived portions. This changes no display or ROM bytes and does not license
the separate Agfa font.

Five files remain in the provenance exceptions outside a blanket grant:

| File | Exception |
| --- | --- |
| `src/drivers/agfa_font_code437.c` | Embedded font original author/terms unresolved |
| `src/drivers/font_code437_8x8.bin` | Identical 2048-byte source font, same unresolved terms |
| `emulator/src/devices/lcd.c` | Printable glyph table origin/terms unresolved |
| `src/load/lcdtest.asm` | Credited Dincer Aydin busy-check adaptation, exact permission unresolved |
| `src/drivers/driver_vera_sd.c` | Original X16 reference/adaptation history unresolved |

Their existing provenance comments remain. Do not label unknown-source portions
MIT, public domain or project-owned. A later permission record or separately
reviewed replacement can change their disposition. Retaining uncertainty permits
an honest project-source policy; it does not authorize redistribution of those
unresolved portions.

## Application and validation after selection

Add the selected root license and README scope; apply appropriate headers only
to reviewed project-owned files, retaining explicit third-party and mixed-file
exceptions. Keep binary/data evidence in metadata and carry original notices.
Review the complete diff before committing. Verify that headers change comments
only, preserve encoding/line endings and executable instructions/data, and keep
pinned provenance payloads/notices unchanged. Use targeted syntax/build checks
for affected file formats; documentation/headers alone do not restart unrelated
game/emulator acceptance. Do not publish a blanket clearance claim.
