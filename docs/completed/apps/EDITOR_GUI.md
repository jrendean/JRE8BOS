# DOS-style editor and shared relocation acceptance

Accepted 2026-12-06. The user reports "everything works" in response to the
requested two-workflow hardware handoff: EDIT presentation/mouse interaction,
and VI insertion/relocation/file transitions. This closes this bounded batch.
Earlier editor functional acceptance remains in [the initial record](EDITOR_FUNCTIONAL_WORKFLOWS.md).

## Accepted scope

- DOS-style ASCII/ANSI colors, boxed menus/dialogs, highlighted choices and help
  bar; blank unused EDIT rows.
- Mouse menu clicks, cursor placement and keyboard handoff, with bounded pointer
  coordinates and no document repaint for motion.
- Shared gap relocation/nonlocal insertion, including VI O placement and grouped
  undo, while contiguous typing stays in the UI module.
- Save, save-as, open and close preserve the terminal session and current display.
  Closing the final buffer or quitting returns to the shell.

The requested physical workflows were:

1. EDIT an untitled ALPHA/BETA document; save UITEST.TXT through its dialog; use
   the mouse File/Save as menu for UICOPY.TXT, place the cursor by clicking, insert
   X and save/quit. Check colors, blank unused rows, stable menus, no save flash
   and the expected saved text.
2. VI UITEST.TXT: g/O, insert TOP, Ctrl-C, then :w, :saveas VICOPY.TXT,
   :e UIEMPTY.TXT, :bd! and :q. Check relocation and file transitions without
   shell exposure or intermediate screen clears; verify saved TOP/ALPHA/BETA.

These are historical acceptance scope, not a standing request to repeat them.
Mouse wheel/drag selection and mouse-operated dialog buttons remain optional
extensions. This report does not claim those features.

## Automatic evidence

Both CPU builds pass their memory/overlay/CRC/stack gates. Existing emulator
checks pass EDIT normal, save-failure and mouse cases; long-row/padding and
rightmost-menu restoration are included. VI typing, nonlocal insertion/O undo,
scrolling, extended file operations and failed saves also pass both CPUs.
Final matched-package extended VI checks pass on both CPUs. Test captures use
one shared host BMP exporter; the BASIC harness compiles with that exporter.
No unrelated BASIC hardware repeat was requested.

| CPU | EDIT 16-character cycles | VI 16-character cycles | EDIT serial bytes |
| --- | ---: | ---: | ---: |
| 6502 | 6080000 | 6429000 | 935 |
| Z80 | 7245000 | 6653000 | 935 |

These are emulator measurements at simulated 10 MHz, not physical timings.
The original 8-million-cycle/4096-byte typing gates remain unchanged. The screen
checks forbid mid-session ANSI clears/terminal switches and pin VERA text during
saves. Reproduce with scripts/test_edit_guest.ps1 and scripts/test_vi_guest.ps1;
logs use output/logs/editor-release-*.log. New checks should target their change.

Accepted artifact hashes: [EDIT](EDITOR_GUI_EDIT_MANIFEST.csv),
[VI](EDITOR_GUI_VI_MANIFEST.csv). Matching packages are staged in output/sd/<cpu>/OS
and managed emulator images are refreshed. Deploy all six editor files together.
Current contracts: [EDIT](../../apps/EDIT.md), [VI](../../apps/VI.md).
