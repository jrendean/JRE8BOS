# Desktop serial terminal

The host frontend owns an 80x30 byte-cell screen and a bounded 512-line history.
It consumes real guest UART output; it does not interpret shell commands or
provide guest services. The portable `terminal.c` model is separate from the
hardware core. Windows paints runs of cells with matching attributes.

Supported presentation controls include CR/LF/BS/TAB, deferred right-margin
wrap, cursor movement/positioning and save/restore, erase screen/line modes,
character/line insert/delete, scrolling margins, index/reverse index, cursor
visibility and autowrap mode. SGR supports 16 ANSI colors, bold, underline,
reverse and reset/default colors. Unsupported extended colors are consumed.
OSC/control strings and character-set designations are consumed without host
side effects. Parameters are bounded; malformed sequences cannot index outside
the screen or parameter array. Bytes above ASCII remain byte glyphs: Unicode,
alternate screen, mouse reporting and complete xterm compatibility are excluded.

The serial viewport follows the cursor. Wheel and Shift+Page Up/Down scroll
through retained lines; Shift+Home/End select oldest/live output. Accepted
serial typing/paste returns to the live view. Output received while scrolled
back keeps the retained view anchored until the oldest lines expire. Full-screen
line scrolling retains history; insert/delete within a region does not.
CSI 2 J clears the screen without moving the cursor or discarding history;
CSI 3 J discards history. CR and LF are independent, and an 80-column CR/LF
line advances once rather than wrapping twice.

Terminal contents and viewport are host presentation and remain excluded from
hardware snapshots/replay identity. Restarting/switching CPUs clears them.
The existing guest serial-capture fixture remains independent of the renderer.

`test_terminal.c` checks independent cell expectations, parser bounds, deferred
wrap, erase modes, SGR, margins, a 600-line history/retention scenario and
deterministic malformed/random byte streams. Native MSVC and Linux GCC/Clang
unit and both-guest desktop smoke evidence is under
`output/logs/emulator-finish/terminal-*`.

Behavioral reference only: Edward Moy, revised by Stephen Gildea and Thomas
Dickey, **XTerm Control Sequences**, Patch 413, December 1, 2026:
https://invisible-island.net/xterm/ctlseqs/ctlseqs.html . No xterm source, glyphs,
tables, publication text or license material was imported. This independent
subset does not claim conformance to every feature in that document.
