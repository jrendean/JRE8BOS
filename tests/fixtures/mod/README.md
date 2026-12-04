# Local MOD test corpus

Put original MOD files in `tests/fixtures/mod/local/`. That directory is ignored
by Git; normal SD staging does not redistribute it. MODPLAY tests may copy the
two small fixtures into ignored private images. Keep the originals
and their names; no renaming or conversion is required yet. Subfolders are fine.

The available 4 KB to 694 KB range is useful. Include a few small files and some
larger examples so later work can distinguish loading, memory and streaming
costs. If known, add a short local note with channel count, tracker/format,
expected playback and any unusual effects. Unknown files are still useful.

The initial inventory records sizes, hashes and signatures. The current proof
selects 1979AA and STARWAR because they fit its below-64-KiB scope. Share or
commit individual fixtures only deliberately.

A bounded native [MODPLAY proof player](../../../docs/MODPLAY.md) now exists.
Private guest images and explicitly staged local test folders may copy the two
small files. Originals remain ignored and unchanged; do not commit or publish
the supplied music. Higher-quality playback, large files and a tracker remain
separate future work.

Initial results for the four supplied files are in [MOD_ASSESSMENT](../../../docs/MOD_ASSESSMENT.md). Re-run the read-only inventory with scripts/inspect_mod.ps1 after adding files.
