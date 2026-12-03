# Local MOD test corpus

Put original MOD files in `tests/fixtures/mod/local/`. That directory is ignored
by Git and is not copied into SD packages or emulator images. Keep the originals
and their names; no renaming or conversion is required yet. Subfolders are fine.

The available 4 KB to 694 KB range is useful. Include a few small files and some
larger examples so later work can distinguish loading, memory and streaming
costs. If known, add a short local note with channel count, tracker/format,
expected playback and any unusual effects. Unknown files are still useful.

When player work begins, inventory byte sizes, hashes and format signatures,
choose an explicit initial compatibility scope, and select a small reproducible
subset. SD-safe names and packaging come later; no player or MOD validation is
implemented in this batch. Share or commit individual fixtures only deliberately.

The planned reusable player/mixer and later tracker editor are tracked in
[NEXT_WORK](../../../docs/NEXT_WORK.md). Current work is the separate
[PSG sequencer](../../../docs/completed/PSG_EFFECTS.md).

Initial results for the four supplied files are in [MOD_ASSESSMENT](../../../docs/MOD_ASSESSMENT.md). Re-run the read-only inventory with scripts/inspect_mod.ps1 after adding files.
