# EDIT.COM

Initial modeless text editor for 6502 and Z80. Type directly into the document;
use text menus or shortcuts for commands. VI and EDIT share the gap buffer,
search, undo, buffer ownership, display, loader and FAT writer implementations.

## Install and start

Copy matching `EDIT.COM`, `EDIT.OVL`, `ELIB.OVL` and `FWRITE.OVL` into the SD
card's `OS` directory. The library/writer are shared with VI; the current EDIT
build leaves those shared binaries unchanged. Normal builds stage all files.
No ROM, SYSTEM.BIN or ATtiny update is required.

Run `EDIT` for an untitled document or `EDIT FILE.TXT`. A missing path starts
an empty document. The first save of an untitled document asks for a path.
The 78-column, 24-row VERA/ANSI view has a menu row, 21 document rows and two
status/prompt rows. Turn off terminal local echo and software XON/XOFF flow
control so Ctrl-S/Ctrl-Q reach the application.

## Menus and shortcuts

F10 or Ctrl-\ opens/closes menus. Left/right selects File, Edit, Search, Buffers
or Help. Up/down selects an item; Enter runs it. Escape or Ctrl-C cancels a
menu/dialog. On serial, Ctrl-\ is the immediate menu toggle; bare Escape still
waits for the OS ANSI decoder's next character.

| Shortcut | Action |
| --- | --- |
| Arrows | Move |
| Ctrl-U / Ctrl-E | Current line start/end |
| Enter / Tab / Backspace | New line, tab, delete preceding character |
| Ctrl-S | Save; prompt for a path if untitled |
| Ctrl-O | Open a second file, or switch to an already-open path |
| Ctrl-Z | Undo the last transaction once |
| Ctrl-C / Ctrl-X / Ctrl-V | Copy/cut the current whole line; paste before the current line |
| Ctrl-F | Literal, case-sensitive find with wrap; Enter accepts |
| F3 / Ctrl-G | Find next |
| F6 / Ctrl-B | Switch between the two buffers |
| F1 | Short keyboard help |
| Ctrl-Q | Quit; if either buffer is dirty, ask before discarding |

File also provides Save as and Close buffer; Buffers provides List buffers.
The quit confirmation applies to **both** buffers. Y discards the unsaved work;
N or Escape/Ctrl-C returns to editing. Closing a dirty buffer requires its own
confirmation. Closing the final buffer exits. Save as adopts its name only on
success. A failed save retains both text and the old name; a failed second-file
load returns to the previous document. Wait for disk operations to finish.

Clipboard operations are line based in this first version. Each transaction
copies/deletes at most 1024 bytes, checked before deletion. Each buffer has one
undo record; contiguous typing and backspacing form a group until movement or
a command ends it. Undo after a save correctly marks the file dirty. Find accepts
up to 31 characters. Paths use the OS maximum of 31 characters plus terminator.
The shared [VI guide](VI.md) defines bank/history ownership and storage failures.

## Bounds and implementation

Each file holds up to 32767 ASCII bytes. CR/CRLF normalize to LF; saves use LF.
Tabs are retained and displayed as one space. Initially six RAM banks and two
catalog slots are owned; the second file adds two banks and one slot. All are
released on exit. VI/EDIT/ELIB use private module format 13; FWRITE remains 12.

The thin `src/apps/edit` policy maps menus/shortcuts to shared transactions.
`scripts/build_editor.ps1` builds either frontend from one source/flag recipe;
`scripts/build_vi.ps1` preserves the existing VI entrypoint. Native app services
still use the existing resident ABI; no editor filesystem/device stack is added.
Changed-run display shadows prevent clears on ordinary typing and menu changes.

| CPU | COM / fixed BSS / fixed end | EDIT.OVL payload / BSS / end |
| --- | --- | --- |
| 6502 | 4241 / 605 / $3FEE | 12979 / 2125 / $7D00 |
| Z80 | 2995 / 605 / $3B10 | 10781 / 1992 / $73E5 |

The existing 512-byte stack gate and $4000 bank-window boundary remain intact.
6502 fixed/UI code space is tight: future growth must reclaim space before
adding features. Shared library/writer budgets remain in [VI](VI.md).
Sixteen typed characters cost 6878000/7146000 simulated cycles (6502/Z80) and
679 serial bytes each. These are emulator measurements, not physical timings.

`make app_6502_EDIT app_z80_EDIT` builds EDIT; `make test_edit` runs the focused
both-CPU guest workflows, including save failure, menu redraws and typing gates.
VI and EDIT use one guest harness and installation recipe; unchanged VI binaries
retain their previous validation evidence. Selection/highlighting, replace-all
and richer document navigation are later extensions, not first-version claims.

## Accepted functional workflows

The user reports these workflows pass; [acceptance](../completed/apps/EDITOR_FUNCTIONAL_WORKFLOWS.md). No earlier BASIC/audio/editor suite
needs repeating. Deploy the matching OS files above before starting.

1. `EDIT EDITONE.TXT`: type ALPHA, Enter, BETA. Ctrl-S saves. Ctrl-U moves to
   BETA's start; Ctrl-C copies the line, Ctrl-V pastes it, Ctrl-Z removes that
   paste. Ctrl-F, type ALPHA, Enter, type `!`, Ctrl-S. Open menus with F10 or
   Ctrl-\\, move between menus/items, then close with Ctrl-\\. Expect no screen
   clear/flicker. Ctrl-Q exits. `TYPE EDITONE.TXT` shows !ALPHA and BETA.
2. `EDIT EDITONE.TXT`: Ctrl-O, type EDITTWO.TXT, Enter, type SECOND. F6 or
   Ctrl-B returns to the first file. Ctrl-Q must ask about unsaved changes in
   the other buffer; N cancels. Open File menu, Down twice to Save as, Enter,
   type EDITCOPY.TXT, Enter. Ctrl-Q, Y discards the unsaved SECOND buffer and
   exits. `TYPE EDITCOPY.TXT` shows !ALPHA and BETA; EDITONE.TXT is retained.

The reported file-command flash is fixed in the shared editor: save/open/close
retain the terminal session and screen cache. The native regression checks
forbid ANSI clear/session-switch sequences and pin VERA text through saves.
Only presentation confirmation remains; combine it with the next DOS-style
EDIT interface check. That keyboard-first presentation is authorized next;
mouse support is secondary.

The staged batch hashes are in [EDIT_MANIFEST.csv](EDIT_MANIFEST.csv).
