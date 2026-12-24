# EDIT.COM

Modeless ASCII/ANSI editor for 6502 and Z80, with a DOS-style blue document,
gray menu and dialogs, one cyan status bar, highlighted choices and a text
mouse pointer. Unused document rows are blank. The layout is project code
inspired by DOS text editors; font provenance is recorded in THIRD_PARTY.md.

## Install and start

Deploy the matching version-16 editor package from `output/sd/<cpu>/OS`:
`EDIT.COM`, `EDIT.OVL`, `VI.COM`, `VI.OVL`, `ELIB.OVL`, `FWRITE.OVL`, and
`FPICK.OVL` for browsing, plus `EDIALOG.OVL` and `EPROMPT.OVL` for EDIT dialogs.
FWRITE and FPICK remain version 12.
The shared library also handles buffer adoption/closure and mouse placement;
VI needs its matching frontend even when only EDIT's appearance is being tested.
No ROM or ATtiny update is needed. Standalone serial Escape requires the current
SYSTEM.BIN; see [serial input](../sdk/SERIAL_INPUT.md).

Run `EDIT` for an untitled file or `EDIT FILE.TXT`. A missing path starts an
empty document. First save of an untitled file asks for a path in a dialog.
The 80-by-25 view has a menu row, a filename frame, 21 document rows of
78 characters, a bottom frame and one combined status/help row.
VERA uses CP437 line and corner glyphs from the already installed font; serial
ANSI uses readable ASCII borders in the same layout. Text-file bytes and the
existing font/palette assets are unchanged. Disable terminal local echo and XON/XOFF
software flow control so Ctrl-S/Ctrl-Q reach the editor.

## Menus, dialogs and shortcuts

Ctrl-L opens the [shared file browser](../sdk/FILE_PICKER.md). Ctrl-O and Save as
use larger gray file dialogs with a filename field, current directory, Files
and Dirs/Drives panes, and OK/Cancel/Help buttons. Tab moves between the filename
and the two panes; arrows choose entries, Left/Right pages and Backspace in a
pane goes to the parent. Enter opens a directory or accepts a file. Typing a
short wildcard pattern in the filename field applies a filter. Escape
cancels without changing the document. Picking a file follows the existing
two-buffer rules; Ctrl-B switches back to the previous buffer.

F10 or Ctrl-\ opens/closes menus. Left/right chooses File, Edit, Search, Buffers
or Help; up/down selects an item, Enter runs it. Menu labels use `^` for Ctrl.
Escape or Ctrl-C cancels a menu/dialog. On serial, Ctrl-\ is immediate;
bare Escape works alone after a short shared-decoder lookahead.

Dialogs show the file/search entry or an explicit Y/N discard question. Enter
accepts an entry; Backspace edits it. File provides Save as and Close, Buffers
provides Next and List. Closing the final buffer exits. Quit checks both buffers;
Y explicitly discards unsaved work, N returns to editing. Save as adopts the name
only on success. Failed saves retain text and the old name; failed second-file
loads return to the previous buffer. File commands retain the terminal session
and current display. Wait for disk completion before further commands.

| Shortcut | Action |
| --- | --- |
| Arrows | Move |
| Ctrl-U / Ctrl-E | Current line start/end |
| Enter / Tab / Backspace | New line, tab, delete preceding character |
| Ctrl-S / Ctrl-O | Save / open a file |
| Ctrl-L | Shared file browser |
| Ctrl-Z | Undo the last editing transaction once |
| Ctrl-C / Ctrl-X / Ctrl-V | Copy/cut the current whole line; paste before the current line |
| Ctrl-F | Literal, case-sensitive find with wrap; Enter accepts |
| F3 / Ctrl-G | Find next |
| F6 / Ctrl-B | Switch buffers |
| F1 | Short keyboard help |
| Ctrl-Q | Quit, with dirty-buffer confirmation |

## Mouse

Move the mouse to position the inverted text-cell pointer. Left-click a menu
name, then an item, or click a document position to place the insertion point.
Clicking outside a menu closes it. Keyboard activity restores the editing caret.
Drag with the left button in the document to highlight a character range.
Ctrl-C/Ctrl-X copy/cut that range; without a selection they retain whole-line
behavior. Ctrl-V pastes the character register or replaces a selected range.
Other keyboard activity clears the selection. Clicking a document position
starts a new selection anchor. Dragging outside document rows does not activate
menus or dialog controls. Status/input-loss events cancel a held gesture.

Wheel reports move the caret and view one line in the reported direction,
bounded by the document; menus/dialogs retain focus and ignore document wheel
navigation. File-dialog wheel reports move its selection instead. VI keeps
keyboard-only navigation. Pointer sensitivity remains fixed.

Click the displayed OK/Cancel or Yes/No buttons to accept/cancel the same
operations as the keyboard. The entry field still accepts typed text; no mouse
text editing or configurable sensitivity is added.

The separate shared browser retains its own row selection/clicking and wheel
movement.

The pointer is clipped to the view. Eight adapter counts per column and sixteen
per row match the current 8x16 display cells; positive PS/2 Y moves upward.
Motion within the same cell skips output. Other motion only restores/moves the
inverted cell, rather than repainting the document. Existing VI-only count and
prefix fields hold EDIT's pointer coordinates/button edge, without extra fixed
state. This is an app-private policy, not a change to OS event formats.

## Bounds, shared code and memory

Each file holds up to 32767 ASCII bytes. CR/CRLF normalize to LF; saves use LF.
Tabs are retained and displayed as one space. Paths and find patterns hold up to
31 characters. Clipboard/delete transactions hold at most 1024 bytes, checked
before deletion. Each buffer has one undo record; contiguous typing/backspacing
forms a group until movement or a command. Undo after save marks the file dirty.

VI and EDIT share one gap buffer, transaction/search/buffer core, fixed frontend,
checked loader and FAT writer. The thin `src/apps/os/edit` policy translates UI
input into that core. Typing at the current gap stays in the UI. Relocation,
nonlocal insertion, save preparation and mouse placement run in ELIB after the
UI returns. VI's O command preserves its above-line insertion/undo behavior.
The full portable text buffer remains the library and fixture reference.

EDIT keeps its 2000-byte character shadow after the history area in the existing
bank object. Fixed low scratch carries each bank call; the UI builds row text
before rendering. One style tag per row handles fixed popup geometry. Moving or
resizing a popup first restores its underlying document. Z80 additionally skips
unchanged filename and bottom-frame rows to avoid bank calls while typing.
Panel updates compare only their clipped rectangle and preserve outside shadow
cells. Frame, list, path and hint have separate invalidation flags; selection
touches only old/new rows and paging leaves unchanged dialog chrome intact.
Wheel direction follows the [system input preference](../sdk/INPUT_PREFERENCES.md)
for the document, Open/Save dialog and shared picker; there is no EDIT-only flag.
Colored output streams through the existing shared VERA
transport, with resident goto synchronizing the console cursor. Palette and
resident driver color state remain unchanged. Cursor hiding restores the cell's
actual attribute. Screen/cache state survives library and writer transitions.

Initially six RAM banks and two catalog slots are owned; a second file adds two
banks and one slot. The shadow adds no banks or slots. All owned resources are
released on exit. Frontend/transfer buffers remain below $4000 and the 512-byte
stack reserve is retained. The cache-size check promotes arithmetic before
checking the four-bank object limit. VI/EDIT/ELIB private format is 16; FWRITE is 12.

EDIT's kind-17 EDIALOG and kind-18 EPROMPT images use $1000-$25FF in exclusive
phases with FPICK. They never extend into resident workspace at $2600. Their
small API paints through the UI's renderer and translates dialog input; directory
enumeration reuses `app_picker_model`, and file operations still use ELIB/FWRITE.
Missing or invalid dialog images fall back to typed prompts. VI does not link
the dialog/picker frontend or load these images.

Rendering borrows the fixed 80-byte feedback field for bank transfers, saving
its contents in flat scratch $4100-$414F. Dialog text/path work uses $4080-$40DF;
buffer switching uses $4060 in the separate ELIB phase. These operations do not
nest; bank transfers never use a bounce buffer in the mapped overlay window.
Only EDIALOG's shared picker model borrows temporary flat file-info/path work
from $4150, above the feedback backup and bounded below $4200. Its persistent
page remains below $2600; other picker consumers keep their allocated workspace.

| CPU | COM / fixed BSS / fixed end | EDIT payload / BSS / end |
| --- | --- | --- |
| 6502 | 4233 / 626 / $3FFB | 14951 / 140 / $7CF3 |
| Z80 | 3096 / 615 / $3B7F | 12825 / 85 / $746E |

6502 UI code is at its region boundary: further features require reclaiming
space. Shared library budgets are in [VI](VI.md). The 16-character typing fixture
at simulated 10 MHz measures 7280000/7753000 cycles (6502/Z80), versus the preceding
format-15 batch's 6129000/7249000. Styled output uses 938 serial bytes. Both
retain the original 8-million-cycle and 4096-byte gates. These are emulator
measurements; first insertion after keyboard relocation also exchanges modules.

## Validation and accepted hardware scope

`make app_6502_EDIT app_z80_EDIT` builds both apps; `make test_edit` runs the
both-CPU guest workflows. The same guest harness checks VI. Each invocation owns
its host executable/images, so concurrent CPU checks cannot overwrite a running
Windows executable. BASIC/editor BMP captures share one host exporter.

Automatic checks cover typing, long-row/padding boundaries, the rightmost menu,
box restoration, ANSI/VERA attributes, save/open/undo, failed saves, Y/N recovery,
mouse bounds/clicks, wheel movement, drag selection, dialog buttons, input-loss
gesture recovery and disk contents. They forbid mid-session clear/terminal
switch sequences and monitor VERA text during saves. Native VI checks also cover
nonlocal insertion, O/grouped undo, horizontal scrolling and file operations.
Accepted original workflows are [archived](../completed/apps/EDITOR_FUNCTIONAL_WORKFLOWS.md).
Accepted hashes are in [the archived manifest](../completed/apps/EDITOR_GUI_EDIT_MANIFEST.csv).

The user accepted the two scoped hardware workflows on 2026-12-06: new EDIT
presentation/mouse interaction and shared VI relocation/file transitions.
[Acceptance and historical steps](../completed/apps/EDITOR_GUI.md). No hardware
repeat is required for that historical batch. The 2026-12-23 interaction and
format-16 visual changes were accepted on both boards on 2026-12-24, including
physical mouse controls. Follow-up [redraw optimization](../completed/apps/EDIT_DIALOG_PERF_20261224.md)
and the global wheel preference are accepted on both boards, 2026-12-24.
The separate [nonroot filename correction](../completed/apps/EDITOR_CWD_PATHS_20261224.md) is accepted on
both boards after matching CRCs and nonroot load/save checks, 2026-12-24.

## Visual references

The 2026-12-23 refinement uses the user-supplied DOS EDIT
[main window](https://www.chaoscontrol.org/static/images/dos-vm-running-autoexecbat.png),
[Open dialog](https://chortle.ccsu.edu/QBasic/AppendixB/020Bopen.gif) and
[Save dialog](https://i.ytimg.com/vi/G6eI6q4ZUmw/maxresdefault.jpg) as visual
references for the frame, single footer and gray file dialogs. Screenshot
creators and reuse terms are unspecified; no image, font or source code was
imported. Changes are project C code in `app_editor_screen`, `app_terminal`
and `os/edit/edit_model`, `edit_dialog`, `edit_prompt`.
The inspected image SHA-256 values (main/Open/Save, in that order) are:

```
12314213A93C92A90E4ADC081F7C49314DC5C41022ACE5750E4521D1F09428C5
7FC4102F116938EDA64EB32C06E5B48A313A2DC2AB645957FB497EBDB854DDB6
94CD61F173372288668670FB723851C65993A5ADC98E0D2F42ABF0E68278285B
```
