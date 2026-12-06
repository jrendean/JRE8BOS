# VI.COM

2026-12-05 [code audit](../completed/audit/VI_CODE_AUDIT.md): cached-launch cleanup now resets both
owned object IDs, and near-full gap movement uses full scratch chunks. Both
compiler fixtures and all five VI guest cases pass on both emulated CPUs.
No mandatory hardware repeat is needed for this bounded lifecycle/copy change.

The first vi-like editor handles one ASCII file on 6502 and Z80. It is a small
modal editor, not a full vi implementation. Its shared text-buffer code is
independent of the UI and filesystem so EDIT.COM can use it later.

## Install and start

Copy matching VI.COM, VI.OVL and FWRITE.OVL from output/sd/<cpu>/OS to the SD
card's OS directory. Existing SYSTEM.BIN, ROM and ATtiny firmware need no change
for the editor. The normal platform build stages these files automatically.

Run `VI TEST.BAS`. A missing file starts an empty document; an existing file
loads before the editor appears. The editor uses a 78-column, 24-row viewport
on VERA and mirrors it to an ANSI serial terminal. Disable terminal local echo.
The last two rows show mode/dirty state and commands or messages. Long lines
scroll horizontally; the document scrolls vertically with the cursor.

## Keys

| Mode | Keys | Action |
| --- | --- | --- |
| Normal | h j k l, arrow keys | Move left/down/up/right |
| Normal | 0, $ | Beginning/end of line |
| Normal | g, G | Beginning/end of document |
| Normal | i, a | Insert at/after cursor |
| Normal | I, A | Insert at beginning/end of line |
| Normal | o, O | Open a line below/above |
| Normal | x, dd | Delete one character/current line |
| Insert | Printable ASCII, Tab, Enter | Insert text |
| Insert | Backspace | Delete preceding character, including a newline |
| Any | Escape, Ctrl-C | Return to normal mode or cancel command entry |
| Normal | :w, Enter | Save the current file |
| Normal | :q, Enter | Quit if unchanged |
| Normal | :q!, Enter | Discard changes and quit |
| Normal | :wq, Enter | Save and quit only after successful save |

On serial, Ctrl-C gives immediate normal-mode feedback. The existing OS UART
decoder holds a bare Escape until the next character while recognizing ANSI
arrow sequences. PS/2 Escape is delivered directly. Ctrl-C does not discard the
document; use :q! explicitly. A failed save leaves the buffer and dirty state
available for retry. A successful save resumes the editor from its RAM cache.

## First hardware check

1. Run `VI TEST.BAS` and wait for the mode/help rows.
2. Press i, type `10 PRINT "VI OK"`, Enter, then `20 END`.
3. Press Escape (or Ctrl-C), then type :q and Enter. Expect an unsaved warning.
4. Type :wq and Enter. At the shell, run `TYPE TEST.BAS`, then `BASIC TEST.BAS`.
   Expect the two saved lines and the output VI OK.
5. Reopen TEST.BAS, press i and type a change. Return to normal mode, use :q!
   and Enter. TYPE must still show the previously saved contents.

The user accepts these workflow steps and the typing responsiveness follow-up.
The physical CPU was not specified; both CPU builds pass automated guest checks.
The agreed initial VI scope is complete. Allow initial module loading and saves
to finish before typing further commands.

## Bounds and implementation

Maximum document size is 32,767 bytes, matching BASIC source capacity. The gap
buffer reserves two RAM banks; a validated editor-code cache reserves a third.
Together they use two catalog slots. No resident ABI changes are required.
Transfer/cache workspaces stay below $4000 while the resident service maps RAM.
The editor and FAT writer alternate in $4200-$7CFF; the existing minimum
512-byte stack reserve remains intact. CPU-specific overlay headers, bounds,
expected editor layout and CRC are checked before execution.

Measured build budgets (payload sizes exclude the 20-byte overlay header):

| CPU | VI.COM / fixed BSS / fixed end | VI.OVL payload / BSS / end |
| --- | --- | --- |
| 6502 | 3435 / 820 bytes / $3D9F | 8821 / 1979 bytes / $6C30 |
| Z80 | 2553 / 820 bytes / $3A2D | 7456 / 1981 bytes / $66DD |

The shared FWRITE payload remains byte-identical to the accepted BASIC build.
File loading normalizes line endings in a fixed 512-byte buffer, avoiding a
separate FAT-chain traversal for every small text-buffer transfer.

### Typing responsiveness

The initial hardware workflow worked but typing was reported very slow. Ordinary
edits now refresh only their document line; cursor movement redraws document rows
only when the viewport changes. A 78x24 shadow view emits only changed runs to
VERA and serial, including the status/command rows. Splitting/merging lines and
scrolling still update all affected rows. The shadow uses 1896 overlay BSS bytes
and no additional banks or resident memory.

For 16 single-character inserts into a short line, the same both-CPU guest test
at simulated 10 MHz measures:

| CPU | Before cycles | After cycles | Speedup |
| --- | ---: | ---: | ---: |
| 6502 | 306,932,000 | 7,282,000 | 42.1x |
| Z80 | 402,648,000 | 6,847,000 | 58.8x |

Serial output falls from 32,895 to 679 bytes on either CPU. These are emulator
measurements, not physical timings or promises for long lines/large gap moves.
The typing fixture checks VERA cells after each character, line splitting and
merging, horizontal scrolling and returning to the document start. It bounds
both cycles and serial bytes to catch a return to full-screen typing redraws.
Retest by replacing both VI.COM and VI.OVL from the matching staged OS folder;
the existing FWRITE.OVL remains unchanged.

Input accepts printable ASCII, tabs and line endings. Binary/non-ASCII and
oversized files are rejected without saving a partial document. CRLF and lone
CR normalize to LF on load; saves use LF. Tabs are preserved but displayed as
one space. Undo, search, counts, registers, save-as and multiple buffers are
future work. Large edits that move a nearly full gap can be slower.

Build with `make app_6502_VI app_z80_VI`, or run scripts/build_vi.ps1 with
-Machine 6502 or z80. `make test_vi` runs both-compiler model fixtures and
both-CPU ROM-to-shell guest checks using the existing emulator. Emulator
feature development remains paused.
