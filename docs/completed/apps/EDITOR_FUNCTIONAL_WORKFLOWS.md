# Editor functional workflow acceptance

User report, 2026-12-06: VI's added search, bounded undo, counts, registers,
save-as and buffer workflows work. EDIT's modeless typing, menus/shortcuts,
clipboard, find, save/open and dirty-file workflows also work. This report did
not restate CPU coverage; the matching software checks passed both CPUs.

The user identified one presentation issue: file commands expose the terminal's
underlying shell, while VERA blanks and redraws. It does not invalidate the
reported functional results. The subsequent shared screen-preservation fix and
requested DOS-style EDIT presentation have their own checks in the active guides.
Do not repeat these whole functional suites for a display-only change.

Original accepted-batch hashes:
[VI](VI_FUNCTIONAL_MANIFEST.csv), [EDIT](EDIT_FUNCTIONAL_MANIFEST.csv).
Current contracts and scoped checks: [VI](../../apps/VI.md), [EDIT](../../apps/EDIT.md).
