# BASIC feasibility profile

For complete current keyword syntax, execution rules, examples, errors and
limits, see the [BASIC language reference](BASIC_REFERENCE.md). This matrix is
the summary of implemented and remaining functionality.

2026-11-25: first runnable C prototype, not a completed general-purpose BASIC.
The [delivery plan](BASIC_PLAN.md) remains the target. No Microsoft dialect or
tokenized-file compatibility is claimed. No external interpreter code imported.
The purpose-built engine is a feasibility candidate; compare a pinned/licensed
small existing C engine before committing to the long-term implementation.

## Implemented profile

| Surface | Current behavior |
| --- | --- |
| Direct mode | `BASIC`; case-insensitive keywords; `BYE` returns to shell |
| Execution from file | `BASIC file.bas`; runs then returns to shell, nonzero on error |
| Program editing | Numbered lines 1..32767, sorted insertion/replacement, bare number deletes; `LIST`, `NEW`, `RUN` |
| Numbers | Signed 16-bit checked integers; single-letter A..Z scalars; initially zero, reset on RUN |
| Expressions | Parentheses, unary sign, `+ - * /`; division truncates toward zero; comparisons `= <> < <= > >=` return -1/0 |
| Output | `PRINT` numeric expressions and quoted literals; semicolon concatenates/suppresses final newline; comma inserts one space |
| Flow | `REM`, colon-separated statements, `GOTO line`, `IF expr THEN line`, `END`, `STOP`; direct-mode jumps report unsupported |
| Files | `LOAD "path.bas"` via OS file reads; ASCII LF/CRLF, strictly increasing numbered nonempty lines; malformed/oversize/failed load preserves program |
| SAVE | Guest ASCII create/replace, including empty programs, using a shared app-local FAT writer overlay; program/variables retained |
| Devices | `LED index,state`: indices 1..2, state 0/1; existing shared LED driver preserves UART MCR bits |
| Cancellation | Ctrl-C at statement boundaries through the existing OS input-event API; unrelated events are consumed while running |
| Limits | 511 source bytes including newlines, at most 79 bytes per numbered line, nesting limit 4 atom levels; fixed workspace, no malloc |
| Errors | Syntax, range/depth, program full, division by zero, missing line, break, file error, unsupported; running errors include line number |

LOAD validates source records, not the grammar of every stored statement.
Statement syntax errors are reported when executed. Runtime errors return to
Ready. Strings are PRINT literals only. Numbered source is the initial format,
not a permanent restriction on the final language. Host callback tests exercise
SAVE behavior; guest acceptance also exercises actual VERA SPI/SD writes.

## Required later slices

The current three-file package and per-region measurements are documented in
[APP_OVERLAYS.md](APP_OVERLAYS.md). Both CPUs pass the 512-byte layout gate;
worst-case stack use still needs measurement. The 511-byte source limit is
unchanged; executable overlays solve code capacity rather than data capacity.

- SAVE code-size gate is resolved by app-local overlays. The original monolithic
  link exceeded the 6502 region; a fixed frontend now retains program/variables
  while engine and writer share a bounded code window. See
  [APP_OVERLAYS.md](APP_OVERLAYS.md) for layout, header and build gates.
  Larger source storage and measured worst-case stack use remain open.
- Compare candidate C interpreters using both compilers and the same fixtures;
  measure numeric runtime, code, BSS and worst-case stack before promotion.
- FOR/NEXT, GOSUB/RETURN, INPUT, INKEY$, DATA/READ/RESTORE, arrays, strings,
  real arithmetic, math functions, structured source and procedures.
- Real arithmetic is needed by the trajectory-game goal; this prototype's
  integer division is not the proposed final default `/` behavior.
- App-linked VERA graphics/sprites/resources/audio, LCD, SNES/mouse and RTC
  bindings; capability/error schemas, timeouts, cleanup and text restoration.
- Banked mutable program/array/string storage through an ownership-checked
  common ABI; raw bank mapping is not an application storage shortcut.
- Directory listing, later file channels and broader media/power-failure
  recovery. Existing FAT replacement is not promised to be power-fail atomic.
- Broader cancellation/input coverage, stack high-water/timing measurements, full
  language conformance, actual hardware checks and future-port acceptance.

Existing emulator models suffice for this prototype's console, file reads and
LEDs. Any binding that exposes an unmodeled device feature must link a concrete
item in the [paused emulator backlog](../emulator/docs/PAUSED.md).
