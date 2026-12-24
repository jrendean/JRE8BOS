# VI.COM

VI is a bounded vi-like ASCII editor for 6502 and Z80, rather than a complete
Vim implementation. Its shared editor core is also the foundation for EDIT.COM.
The original edit/save/typing workflow was accepted previously; the extensions
below have separate, scoped hardware checks.

## Install and start

Deploy matching version-15 `VI.COM`, `VI.OVL` and `ELIB.OVL`, plus version-12
`FWRITE.OVL` and `FPICK.OVL` under `OS`.
Run `VI TEST.BAS`. A missing file starts an empty document. The editor needs no
ROM or ATtiny update. Standalone serial Escape requires the current SYSTEM.BIN;
see [serial input](../sdk/SERIAL_INPUT.md). The viewport has 78 columns, 22 document
rows and two status/prompt rows, mirrored to an ANSI terminal with local echo off.

## Keys and commands

`:browse` opens the [shared file browser](../sdk/FILE_PICKER.md). Choose with
arrows/Enter or the mouse; Escape cancels. Existing `:e path`, two-buffer limits
and file-content validation still apply.

Wheel reports move the caret and viewport one line in the reported direction,
bounded by the document. An active command/search prompt retains focus and
ignores document wheel navigation. This format-15 extension shares EDIT's
screen/input code and requires the matching package.

| Context | Keys | Action |
| --- | --- | --- |
| Normal | h j k l, arrows | Move; normal letters accept a count |
| Normal | 0, $, g, G | Line start/end, document start/end |
| Normal | 1G, 12G | Go to the first/twelfth line; uncounted G goes to EOF |
| Normal | i a I A o O | Insert at/after cursor, line start/end, new line below/above |
| Insert | ASCII, Tab, Enter, Backspace | Insert text or delete preceding character |
| Any | Escape, Ctrl-C | Cancel entry or return to normal mode |
| Normal | x, dd, yy | Delete characters, delete lines, copy lines |
| Normal | p, P | Paste after/before the cursor or current line |
| Normal | u | Undo the last editing transaction once; no redo |
| Normal | /text, ?text, Enter | Literal, case-sensitive forward/backward search with wrap |
| Normal | n, N | Repeat search in the original/opposite direction |
| Normal | :w [path], :saveas path | Save; adopt a new path only after success |
| Normal | :wq [path] | Save and quit if the other buffer is also clean |
| Normal | :e path | Open another file, retaining the current buffer |
| Normal | :browse | Pick a file with the shared browser |
| Normal | :bn, :bnext, :b1, :b2 | Switch buffers |
| Normal | :buffers, :ls | List paths and dirty indicators |
| Normal | :bd, :bd! | Close current buffer; ! explicitly discards changes |
| Normal | :q, :q! | Quit when both buffers are clean, or explicitly discard both |

Press Enter after colon commands. Decimal counts 1..999 apply to h/j/k/l, x,
dd, yy, p/P, n/N and G. Operator counts multiply (`2d3d` deletes six lines),
capped at 999. Counts do not repeat insert sessions. Prefix a copy/delete/paste
with a double quote and a lowercase letter to select register a..z: `"ayy`,
then `"ap`. Ordinary p/P uses the last copied/deleted register. Registers are
shared between buffers. This implements named registers, not Vim's complete
numbered/append/black-hole register rules.

Search is literal, up to 31 characters, with overlapping matches supported.
There are no regular expressions, substitutions or search history. Empty /
or ? repeats the saved pattern in that direction. Failed searches retain the
cursor. Search/copy/load checkpoints can cancel before destructive work;
partially completed storage I/O is reported rather than presented as success.

Each buffer has one undo record. Contiguous typed characters, including
backspaces within that insertion, form one transaction until movement or normal
mode ends the group. Undo consumes the record. Copying does not replace undo.
Saving retains undo; undoing after a save correctly marks the document dirty.
Deleting/replacing or copying more than 1024 bytes in one transaction is rejected
before deletion. Each of 27 register slots holds at most 1024 bytes; longer
insertions can still be undone because undo removes their inserted span.

Failed saves retain the document and its previous path. Failed second-file
loads return to the previous buffer. A third distinct file is rejected until a
buffer is closed; opening an already-open path selects that buffer instead.

On serial, Escape returns to normal mode after the shared decoder's short
lookahead; Ctrl-C is immediate. Wait for loading and save
completion before entering further commands.

## Memory and shared implementation

Each document holds at most 32767 bytes in two RAM banks. Initially VI owns six
banks and two catalog slots: two document banks plus four banks for checked code
images, two independent undo slots and registers. A second buffer adds two banks
and one slot. All owned resources are released on quit and startup failure.

`app_text_buffer` owns gap movement. `app_editor_model/search/buffers` own editing
transactions, literal search and buffer metadata. `app_editor_input/screen` own
bounded input and changed-run display updates. `app_editor_app` is the fixed
frontend and ownership/save coordinator, reused by thin VI/EDIT entrypoints.
`ELIB.OVL` runs less frequent operations after the UI returns. UI BSS, including
the shadow view, survives these transitions. Contiguous typing stays in the UI;
gap relocation, nonlocal insertion and save preparation use the shared library.
O retains its above-line placement and grouped undo. This recovers UI code
space for both editors; the first insertion after navigation exchanges modules.
The shared FWRITE implementation owns disk replacement; there is no editor FAT
or device-driver copy. File loads read 512-byte blocks, normalize CR/CRLF to LF,
and reject non-ASCII/binary/oversized input. Tabs are retained and display as one
space. Saves use LF.

The fixed frontend and bank-transfer buffers remain below $4000. UI/library/
writer overlays alternate at $4200-$7CFF, retaining the 512-byte stack gate.
VI/ELIB use private format 15; shared FWRITE remains format 12. Headers, CPU,
CRC and exact expected module layouts are checked. The build rejects code/history
storage exceeding a four-bank object. cc65 static locals are scoped to editor
modules, which do not recursively reenter their own routines; fixed frontend
uses its original automatic-local convention.

| CPU | COM / BSS / fixed end | UI payload / BSS / end | ELIB payload / BSS / end |
| --- | --- | --- | --- |
| 6502 | 4152 / 607 / $3F97 | 11434 / 1992 / $7672 | 14416 / 674 / $7CF2 |
| Z80 | 2988 / 607 / $3B0B | 9243 / 1913 / $6D94 | 12068 / 512 / $7324 |

The previously accepted focused 16-character typing check at simulated 10 MHz measured 6429000
cycles on 6502 and 6653000 on Z80, with 679 serial bytes each. These are emulator
measurements, not physical timings or promises for long lines/large gap moves.
History/search operations exchange larger modules and can take longer than
ordinary typing; they do not clear the terminal for each operation.

## Validation and hardware evidence

Build with `make app_6502_VI app_z80_VI`. `scripts/test_vi.ps1 -Guest` runs the
both-compiler model/lifecycle tests and focused ROM-to-shell guest cases.
Portable models select `APP_EDITOR_PORTABLE_SCRATCH`: their linked image can
occupy the hardware scratch address, so buffer switching uses compiler-allocated
storage there. Deployed editors retain fixed scratch and their measured bounds.
Both model CPU runs are cycle-bounded. The independent ownership fixture also
rejects an unexpected picker invocation instead of requiring the real dialog.
The user reports these functional workflows pass; [acceptance](../completed/apps/EDITOR_FUNCTIONAL_WORKFLOWS.md). These three workflows
record the accepted scope, not a new request to repeat it:

1. `VI VIONE.TXT`: i, type ALPHA, Enter, BETA, Enter, ALPHA. Ctrl-C, g,
   `/ALPHA` Enter, n, N; expect movement between the two matches. Try 1G then 2j.
2. g, `2x`, u: ALPHA returns. `"ayy`, G, `"ap`: a copied ALPHA line appears.
   u removes the pasted line. `:w` Enter saves VIONE.TXT.
3. `:saveas VICOPY.TXT` Enter, `:e VITWO.TXT` Enter, i, type SECOND, Ctrl-C.
   `:bn` Enter returns to ALPHA/BETA/ALPHA; `:buffers` Enter lists both files.
   `:bn` Enter, `:bd!` Enter discards SECOND and returns to VICOPY.
   `:q` Enter exits. `TYPE VICOPY.TXT` shows the three saved lines.

File commands now preserve the terminal session and cached display, including on
failed saves. Both-CPU guest checks forbid terminal switches/clears during these
operations and monitor VERA cells during saves. The user accepted this display fix and shared relocation check on 2026-12-06;
[archived scope](../completed/apps/EDITOR_GUI.md). Deploy all six matching editor
files listed in [EDIT](EDIT.md#install-and-start); the shared library changed.

Keep this contract active; historical audit
acceptance remains in [VI_CODE_AUDIT](../completed/audit/VI_CODE_AUDIT.md).

Accepted hashes are in [the archived manifest](../completed/apps/EDITOR_GUI_VI_MANIFEST.csv).
