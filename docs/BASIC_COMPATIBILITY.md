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
| SAVE | Core callback and round-trip fixtures exist; guest command explicitly reports Unsupported; app-local FAT writer does not fit yet |
| Devices | `LED index,state`: indices 1..2, state 0/1; existing shared LED driver preserves UART MCR bits |
| Cancellation | Ctrl-C at statement boundaries through the existing OS input-event API; unrelated events are consumed while running |
| Limits | 511 source bytes including newlines, at most 79 bytes per numbered line, nesting limit 4 atom levels; fixed workspace, no malloc |
| Errors | Syntax, range/depth, program full, division by zero, missing line, break, file error, unsupported; running errors include line number |

LOAD validates source records, not the grammar of every stored statement.
Statement syntax errors are reported when executed. Runtime errors return to
Ready. Strings are PRINT literals only. Numbered source is the initial format,
not a permanent restriction on the final language. Host callback tests exercise
SAVE behavior without suggesting that guest disk writes already work.

## Required later slices

Initial native build checkpoint (2026-11-25): 6502 BASIC.COM is 11,436 bytes,
BSS is 1,177 bytes, and 8,379 bytes remain between BSS and `$7F00`. Z80
BASIC.COM is 8,656 bytes; BSS ends at `$7C9B`, leaving 613 bytes before `$7F00`
(the 512-byte validation gate passes). These are layout reserves, not measured
worst-case stack usage. The fixed Z80 BSS layout is already a growth constraint.

- Storage/loader feasibility for guest SAVE and a larger language: current
  6502 full-FAT SAVE link experiment exceeds the app RAM region by 6,248 bytes
  in CODE alone, before completing the link. Preserve resident memory reserves.
  Compare a smaller shared writer, a measured small OS service used by several
  apps, or portable executable overlays. Do not add a BASIC-only resident API.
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
- SAVE failure/overwrite/recovery semantics, directory listing and later file
  channels. Existing FAT replacement is not promised to be power-fail atomic.
- Broader cancellation/input coverage, stack high-water/timing measurements, full
  language conformance, actual hardware checks and future-port acceptance.

Existing emulator models suffice for this prototype's console, file reads and
LEDs. Any binding that exposes an unmodeled device feature must link a concrete
item in the [paused emulator backlog](../emulator/docs/PAUSED.md).
