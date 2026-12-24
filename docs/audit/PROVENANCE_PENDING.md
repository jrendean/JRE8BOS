# Remaining provenance facts

Follow-up 2026-12-24 for selected work item **2**, after the current-system
capacity changes. This page retains the 2026-12-23 retrieval findings below. The
[completed investigation](../completed/audit/PROVENANCE_REVIEW.md) remains the
evidence owner. This pass identifies the next concrete evidence needed; it
does not reopen that audit or assign new terms to existing material.

The currently accessible [Agfa repository README](https://github.com/misterblack1/agfa_compugraphics_9000ps#license)
still describes educational/preservation purposes and credits Adrian Black's
firmware work. It does not identify explicit font/palette redistribution terms.
This observation is about the page available in this pass, not a new pinned
import or a claim about every historical revision. The Dincer listing and
pinned X16 license page were unavailable through the browser used for this
follow-up; their prior recorded comparisons remain the evidence. Failed
retrieval adds no source or permission facts.

Local history still exposes the LCD table as already present at its first
recorded introduction. No newly supplied import record resolves its origin.
The offline provenance verifier passes existing asset bytes, notices, runtime
archive and LCD payload identity after the source-folder migration. Identity
verification cannot recover a missing author, import revision or permission.

| Open fact | Evidence needed to close it |
| --- | --- |
| Agfa font, C and binary copies | Original font author/source plus explicit applicable terms; a firmware authorship statement alone does not answer this |
| Emulator LCD table | The immediate original table/source and applicable terms, or a separately scoped replacement with documented source and display review |
| Legacy LCD busy-check adaptation | The originally consulted example/version and applicable permission; the already credited source family is known |
| VERA SD adaptation history | The original source file/revision and identification of copied/adapted portions, if any; the existing behavior comparison pin is not that record |
| cc65 example import metadata | Original download revision/date if recovered; accepted runtime reconstruction does not need repeating |

If original import notes or author replies later become available, retain the
exact source/revision, applicable statement, date and affected local payloads,
then update THIRD_PARTY and the bounded evidence record. Requests to authors
would ask these specific questions; none have been sent. Changing existing
fonts, palettes or optional legacy assembly requires its own reviewed scope.

## Licensing handoff, 2026-12-24

**Palette source resolved by complete comparison:** the existing 512-byte
palette is byte-identical to the freshly retrieved, pinned MIT VERA
`palette_ram.mem`. The project now explicitly adopts that licensed source and
retains Frank van den Hoef's exact notice. [Evidence and scope](PALETTE_PROVENANCE_20261224.md).
No colors/ROMs change and no new visual acceptance is required. This does not
license the separate Agfa CP437 font or reconstruct Agfa's import history.

Fresh public-source review still finds the Agfa README's educational/preservation
description and Adrian Black firmware credit, without explicit font/palette
terms. The current [VERA directory listing](https://github.com/misterblack1/agfa_compugraphics_9000ps/tree/main/agfa-monitor/vera)
does not supply a separate grant in the retrieved material. Attempts to retrieve
the asset README/palette and pinned X16 license through the browser failed;
those failures establish no new permission or source facts. Existing pinned
comparisons remain the evidence, not a newly inferred import revision.

The [published cc65 customization guide](https://cc65.github.io/doc/customizing.html)
still identifies Bruce Reidenbach and the matching custom-target examples.
Its missing original download date/revision is historical metadata, distinct
from the retained cc65 license and verified runtime composition. That missing
date does not prevent retaining/applying the established third-party notice.

The indexed [Dincer v_scroll listing](https://www.dinceraydin.com/files/v_scroll_asm.htm)
still identifies the credited source family. Site searches surfaced different
terms for different tools; none establishes a grant for this LCD routine.
Do not transfer the PIC assembler's statement or a character calculator's terms
to v_scroll. Direct listing/home/disclaimer retrieval remained unavailable in
this browser pass. No author contact was made.

Searching a distinctive LCD glyph tuple finds other conventional 5x7 tables,
including [Newhaven's library discussion](https://support.newhavendisplay.com/hc/en-us/community/posts/10072287179287-NHD-2-23-12832UCB3-C-Library).
A tuple match is not a 475-byte identity check, original import evidence or a
license chain. No replacement font/table or new upstream implementation was
imported, and the existing unknown-origin disposition remains.

Local history still places the LCD table at its first introduction and the
five X16 behavioral comments in the SD driver's first commit. There is no newly
supplied import record that resolves either. Available-source work for item 2
is complete with the palette source resolved and the remaining external gaps;
it is not a claim that the
missing permissions have been obtained.

For item 1, choose a policy for **project-authored portions**, preserve existing
zlib/MIT/BSD/cc65 notices (including the resolved palette), and keep unresolved
font/LCD/legacy-SD records
outside any blanket grant. A project license cannot supply someone else's
missing permission. Unknown-source portions need explicit terms, a separately
reviewed sourced replacement or exclusion before claiming a fully cleared
redistribution package. No outbound license or ownership is assigned by this
provenance follow-up.
