# EDIT.COM

Modeless ASCII/ANSI editor for 6502 and Z80, with a DOS-style blue document,
gray menu/status bars, boxed menus and dialogs, highlighted choices and a text
mouse pointer. Unused document rows are blank. The layout is project code
inspired by DOS text editors; font provenance is recorded in THIRD_PARTY.md.

## Install and start

Deploy the matching version-15 editor package from `output/sd/<cpu>/OS`:
`EDIT.COM`, `EDIT.OVL`, `VI.COM`, `VI.OVL`, `ELIB.OVL`, `FWRITE.OVL`, and
`FPICK.OVL` for browsing. FWRITE remains version 12.
The shared library also handles buffer adoption/closure and mouse placement;
VI needs its matching frontend even when only EDIT's appearance is being tested.
No ROM or ATtiny update is needed. Standalone serial Escape requires the current
SYSTEM.BIN; see [serial input](../sdk/SERIAL_INPUT.md).

Run `EDIT` for an untitled file or `EDIT FILE.TXT`. A missing path starts an
empty document. First save of an untitled file asks for a path in a dialog.
The view has 78 columns, a menu row, 21 document rows and two status/help rows.
VERA uses CP437 line and corner glyphs from the already installed font; serial
ANSI uses readable ASCII borders in the same layout. Text-file bytes and the
existing font/palette assets are unchanged. Disable terminal local echo and XON/XOFF
software flow control so Ctrl-S/Ctrl-Q reach the editor.

## Menus, dialogs and shortcuts

Ctrl-L opens the [shared file browser](../sdk/FILE_PICKER.md). Ctrl-O still
accepts a typed path; Tab in that Open dialog switches to the browser. Escape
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
| Ctrl-L / Tab in Open | Shared file browser |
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
navigation. This also works in VI. Pointer sensitivity remains fixed.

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

EDIT keeps its 1872-byte character shadow after the history area in the existing
bank object. Fixed low scratch carries each bank call; the UI builds row text
before rendering. One style tag per row handles fixed popup geometry. Moving or
resizing a popup first restores its underlying document. Z80 additionally caches
proven blank row tails to avoid costly small bank calls. Static menu/help bars
skip repeated reads. Colored output streams through the existing shared VERA
transport, with resident goto synchronizing the console cursor. Palette and
resident driver color state remain unchanged. Cursor hiding restores the cell's
actual attribute. Screen/cache state survives library and writer transitions.

Initially six RAM banks and two catalog slots are owned; a second file adds two
banks and one slot. The shadow adds no banks or slots. All owned resources are
released on exit. Frontend/transfer buffers remain below $4000 and the 512-byte
stack reserve is retained. The cache-size check promotes arithmetic before
checking the four-bank object limit. VI/EDIT/ELIB private format is 15; FWRITE is 12.

| CPU | COM / fixed BSS / fixed end | EDIT payload / BSS / end |
| --- | --- | --- |
| 6502 | 4169 / 607 / $3FA8 | 14951 / 145 / $7CF8 |
| Z80 | 3051 / 607 / $3B4A | 12547 / 49 / $7334 |

6502 UI code is at its region boundary: further features require reclaiming
space. Shared library budgets are in [VI](VI.md). The 16-character typing fixture
at simulated 10 MHz measures 6129000/7249000 cycles (6502/Z80), versus the initial
EDIT's 6878000/7146000. Styled output uses 935 serial bytes rather than 679. Both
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
repeat is required for that historical batch. The 2026-12-23 format-15 interaction
extensions still need a scoped physical check after both cards are updated.
