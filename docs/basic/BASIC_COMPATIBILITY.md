# BASIC compatibility with GW-BASIC 3.23

The finite initial integer release scope and acceptance gates are defined in
[BASIC_RELEASE_CHECKLIST.md](completed/BASIC_RELEASE_CHECKLIST.md); the broader roadmap remains separate.

For complete current keyword syntax, execution rules, examples, errors and
limits, see the [BASIC language reference](BASIC_REFERENCE.md). This matrix is
the summary of implemented and remaining functionality.

The shipped interpreter targets a documented subset of GW-BASIC 3.23
numbered ASCII source plus the board extensions. See the
[scope and validation](BASIC_NEXT_WORK.md#gw-basic-323-target-for-item-6).
Check each feature against the table below. Use numbered ASCII for exchange
between CPUs or with EDIT.COM.

## Runtime 29

Use the [language reference](BASIC_REFERENCE.md) for exact syntax.
Check these two behaviors when migrating programs.

| Earlier program | Current behavior | Source for this profile |
| --- | --- | --- |
| `A=RND(10)` | Any positive argument advances one fractional sample | `A=INT(RND*10)` for 0 through 9 |
| `OPEN "LOG.TXT" FOR OUTPUT AS #1` | Replaces the file at CLOSE | Use `FOR APPEND AS 1` to keep existing bytes |

RND(0) repeats the last value. A negative argument restarts the same local
sequence on both CPUs. The [channel limit](BASIC_REFERENCE.md#sequential-files)
applies to the whole file. See the [guest checks](../../tests/basic/README.md).

## GW-BASIC 3.23 source comparison

GW-BASIC 3.23 is the selected language target for [item 6](BASIC_NEXT_WORK.md#gw-basic-323-target-for-item-6).
The format-29 BASIC runtime produced the same results in the 6502 and Z80
guests at 10 MHz. Enter each line in direct mode, use RUN, then NEW
before the next case. For comparison, start each reference case at column one
with the same console width. Record exact spaces, signs and line endings.
Run `tests/basic/smoke.ps1 -Case gw-baseline` with a current guest harness.
The reference column records the manual expectations for these seven cases. An original GW-BASIC binary has
yet to be run for comparison.

| Numbered source line | Default launch | Reference behavior to verify |
| --- | --- | --- |
| `10 PRINT 7/2` | 3.5 | 3.5 |
| `10 PRINT -7\2` | -3 | -3 |
| `10 PRINT 10 MOD 4` | 2 | 2 using infix MOD |
| `10 PRINT "A","B"` | B starts at column 15 | B starts at column 15 |
| `10 PRINT "A";"B"` | AB | AB |
| `10 SCORE%=42:PRINT SCORE%` | 42 | 42 |
| `10 DIM A(2,3):A(2,3)=7:PRINT A(2,3)` | 7 | 7 at the inclusive upper bounds |

Compare [arithmetic precedence](https://kayprojournal.com/images/7/7d/GW-Basic_UG_3.2.pdf#page=36)
and [PRINT zones](https://gw-basic.netlify.app/files/tuts/gw-man/print).
Keep regression cases for the `10 MOD 4`, integer division, seeded random
sequences and graphical PRINT while adding GW-BASIC behavior.

## Source additions

Both guests accept the `?` abbreviation for PRINT and the
`IF expression GOTO line [ELSE arm]` form. Run `gw-source` to check direct
and stored execution on both CPUs. The seven `gw-baseline` examples record the initial arithmetic and layout checks. Shared decimal scanning keeps 1..32767 line
numbers and the -32768 literal distinct. Relative to the preceding build,
6502 BASIC/BASICIO/BASICSTR images changed by -66/-157/-10 bytes, and Z80
by -111/-254/-21 bytes. Other 6502 image changes were BASICDEV -10,
BASICMEM -10 and BASICFIL -10. The tightest image (6502 BASICSTR) still has
17 bytes free at that point in the historical build.

## Launch and PRINT

`BASIC [path]` uses one syntax for direct and stored programs. Use a matching
private format 29 package on both CPUs. See the [PRINT rules](BASIC_REFERENCE.md#print).

Compared with the measured shorthand/IF build, 6502 BASICCTL grew from 7122
to 8077 bytes and BASICSTR from 15087 to 15103. Z80 BASICCTL grew from 5195
to 5977 bytes and BASICSTR from 14029 to 13918. The fixed context gains two
bytes. 6502 BASICSTR has one byte left and the new control slot has 114
bytes free. The overlay build and memory gate preserve the existing stack
reserve, input ring capacity, source size and bank counts. In the interactive
`gw-print` fixture at a simulated 10 MHz the 6502 and Z80 guests took 53.96
and 55.27 host seconds respectively, including boot and multiple launches.
GW console output transfers each completed item to the control module. The
ordinary console still emits directly.

## Implemented profile

| Surface | Current behavior |
| --- | --- |
| Direct mode | `BASIC`; case-insensitive keywords; `BYE` returns to shell |
| Board capabilities | `DEVICE(0..6)` wraps shared app capability declarations, returning -1/0; checked selectors, no attachment probes; see language reference |
| Shared input | Nonblocking INKEY$, bounded POLL, STICK/STRIG ports 1..4, signed mouse/wheel/buttons/loss samples; locally detected loss precedes fresh retained state, and retained-bank read faults report loss in the current sample |
| Frames | FRAME 1..60, bounded VERA polling and Ctrl-C, explicit Frame timeout |
| Bitmap graphics | SCREEN 0/1, CLS/COLOR, checked PSET/LINE/CIRCLE, PALETTE, opaque 40x30 TEXT, graphical PRINT/LOCATE with clipping and explicit SCROLL; shared cleanup on completion/error/break |
| PSG audio | SOUND with checked raw frequency/volume/waveform/route; MUTE and automatic ownership cleanup |
| Sprite resource | SPRLOAD quoted path[,image] loads four exact 128-byte raw 16x16 4bpp resources; SPRITE x,y[,visible[,slot[,image]]] selects one of four resources for four logical instances (hardware 0,2,3,4), with checked coordinates and shared cleanup. Initial one-image instances are hardware-accepted; four-resource extension also hardware-accepted on both systems (GFXCHK.BAS, 2026-12-02) |
| Execution from file | `BASIC file.bas`; runs then returns to shell, nonzero on error |
| Program editing | Numbered lines 1..32767, sorted insertion/replacement, bare number deletes; `LIST [range]`, `NEW`, `CLEAR`, `RUN [line]` |
| Numbers | Four-byte singles and checked % integers, 26 named numeric scalars; initially zero, reset by RUN, CLEAR, NEW and LOAD |
| Arrays | Explicit numeric `DIM A(upper)` or `DIM A(row,column)`; zero-based inclusive bounds, zero-filled single-precision or % cells, separate scalar/array names, 30,581-byte shared pool |
| Expressions | LEN/ASC/VAL in all numeric expression contexts; parentheses, unary sign, `+ - * /`; / preserves fractions and \ truncates the quotient; comparisons `= <> < <= > >=` return -1/0 |
| Strings | 26 named strings, initially empty; [LET] assignment, + concatenation, parentheses; 255-byte checked values; one lazy four-bank string pool, no implicit conversion |
| String arrays and mutation | Explicit one-dimensional DIM A$(upper), separate scalar/array names; 101 elements total; INPUT and MID$ assignment accept elements; unsigned byte comparisons return -1/0 |
| String functions | LEN and ASC return counts or codes, VAL accepts fractional numbers; CHR$/STR$/LEFT$/RIGHT$/MID$ return strings; full expressions, byte semantics, checked integer bounds and shared nesting limit |
| Numeric functions | ABS, SGN, INT, FIX, CINT, CSNG, infix MOD, RANDOMIZE and fractional RND with optional argument. The board generator supports replay and reseeding. |
| Output | `PRINT` or `?` numeric and string expressions; semicolon concatenates/suppresses final newline; comma advances to a 14-column zone |
| Flow | `REM`, colon-separated statements, `GOTO line`, `ON n GOTO list`, `IF expr GOTO line [ELSE arm]`, inline/nested `IF expr THEN arm [ELSE arm]`, `END`, `STOP`; nearest ELSE and physical-line branch scope; direct jumps report unsupported |
| Loops | `WHILE expression` and `WEND`, `FOR A=start TO limit [STEP increment]`, `NEXT [A]`; captured bounds/step, inclusive signed loops, zero-iteration skips; eight active loops |
| Subroutines | `GOSUB line`, `ON n GOSUB list`, `RETURN` and optional target by line number. Same-line/next-line continuation, eight nested/recursive calls, shared variables; RETURN unwinds callee loops |
| Interactive input | `INPUT A`, `INPUT "prompt";A(2)`, `INPUT A$`; one signed decimal number or whole string A$..Z$, numeric scalar/array targets, validation/retry, Backspace/Delete/Ctrl-U, Ctrl-C cancellation discards the cancelled entry's buffered characters |
| Program data | Mixed integer/quoted-string `DATA` lists, `READ A[,B$(2)...]`, `RESTORE [line]`; sequential scan across banks, explicit Bad DATA/Out of DATA errors |
| Files | `LOAD "path.bas"` via OS file reads; ASCII LF/CRLF, strictly increasing numbered nonempty lines; malformed/oversize/failed load preserves program |
| Sequential files | Two channels with one OUTPUT or APPEND draft, PRINT #, explicit and end-of-program CLOSE; LINE INPUT into scalar/string-array targets, CR/LF/CRLF and 255-byte records, EOF(1..2), deterministic cleanup; see [read-channel validation](completed/READ_CHANNELS.md) |
| Directory listing | `FILES ["directory"]`, direct/stored and text-mode only; OS paths, one name per line, `/` for directories, close on success/error/Ctrl-C; accepted on both systems (2026-12-02) |
| SAVE | Guest ASCII create/replace, including empty programs, using a shared app-local FAT writer overlay; program/variables retained |
| Devices | `LED index,state`: indices 1..2, state 0/1; existing shared LED driver preserves UART MCR bits |
| Cancellation | Ctrl-C at statement boundaries and long frame/drawing checkpoints; other input is retained in bounded queues for the device bindings |
| Limits | 32,767 source bytes including newlines; at most 79 bytes per numbered line; nesting limit 4 atom levels; no malloc |
| Errors | Syntax, range/depth, program full, division by zero, missing line, break, file error, unsupported; running errors include line number |

LOAD validates source records, not the grammar of every stored statement.
Statement syntax errors are reported when executed. Runtime errors return to
Ready. Strings support A$..Z$, literals, parentheses, + concatenation and INPUT; 255 bytes per value. Numbered source is the initial format,
not a permanent restriction on the final language. Host callback tests exercise
SAVE behavior; guest acceptance also exercises actual VERA SPI/SD writes.

The ordered non-audio backlog is maintained in
[BASIC_NEXT_WORK](BASIC_NEXT_WORK.md); completed performance evidence is archived
separately from active release gates.

## Bank limits

The `gw-storage` case uses a named numeric array alongside a string, reruns
the program, inspects both from the prompt, then uses numeric and string
arrays together after NEW. All values fit the board's four catalog slots.
One execution workspace occupies four banks and supplies 30,581 bytes of numeric
array space. The final odd byte cannot hold an additional integer.

## Integer literals and SWAP

Hexadecimal and octal constants use a 16-bit two's-complement
interpretation. The `gw-bases` guest case checks signed boundaries, malformed
tokens, quoted source, percent constants and swapping variables with indexed
values. SWAP accepts integer targets. String SWAP is open.

## Source names

The `gw-names` case checks direct and numbered long names, trailing % and $,
mixed case, embedded periods, apostrophe comments, file launches and the
original spelling after RUN, LIST, SAVE, LOAD and editing. Execution uses
one single-precision slot per distinct numeric name, with checked conversion for % variables and one string slot per distinct
string name. The GW-BASIC manual describes a larger type system and significant-name rules. The local limits
are in the [language reference](BASIC_REFERENCE.md#long-names-and-integer-suffixes).

## Clock functions

`DATE$` and `TIME$` return strings as described in the [DATE$](https://gw-basic.netlify.app/files/tuts/gw-man/dates)
and [TIME$](https://gw-basic.netlify.app/files/tuts/gw-man/times) manual entries.
The `rtc` guest case on both CPUs sets the emulated MCP7940N to leap day and checks a
24-hour time, a minute change, comparisons and failed reads. Clock setters
are outside the read-only interface. Device failures report Unsupported.

## Character display

`LCD CLEAR`, `LCD LOCATE x,y` and `LCD PRINT expression` use the same 20×4
controller and coordinates on both machines. The
`lcd` case exercises all four rows through the emulated bus and checks
that malformed statements preserve the display. Physical acceptance of
`BASIC BASIC\DEMOS\LCD.BAS` is pending on both boards.

## GW integer operators

BASIC evaluates `-7\2` as -3 and `10 MOD 4` as 2. The
`gw-integer` guest case covers signs, chained operators, mixed precedence,
integer limits, zero divisors and an assignment using LEN. The default
launch preserves the baseline program results above. Slash performs single-precision division. The gw-real case checks fractions and conversion to integer operands.

BASICEXT handles expression preparation in private format 29. BASICSTR remains
responsible for string assignment and PRINT. The new role uses the existing
file/media and memory cache slot, which can cause more SD reads when a program
alternates those operations with prepared expressions. BASICNUM holds the expression evaluator and its scalar table in the auxiliary window.

## Platform limits and optional extensions

The twelve-file format-29 package is documented in APP_OVERLAYS.md. Source
and language limits are retained. POLL drains at most 2048 events, servicing
the adapter throughout; 6502 retains 2047 events in existing banked space,
while Z80 retains its motion coalescer and 31-event ordinary queue. Buffer
overflow remains observable through MOUSE(4). Source
remains 32,767 bytes and strings remain 255 bytes. BASIC-A reserves four banks,
BASIC-B four, numeric arrays two lazily and strings four lazily: 14 banks and
four catalog slots at peak. Additional BASIC-A storage holds private state and
validated module caches. The 512-byte stack gate and OS ABI 0x002E are unchanged.

Edits/LOAD commit by swapping source handles after success. SAVE stores only
ASCII source. RUN/NEW/successful LOAD clear arrays/strings; failed LOAD, edits,
SAVE and runtime errors retain them. Exit releases all objects. Loop/call stacks
use logical offsets and are not saved. Deploy all twelve matching package files.

- SAVE code-size gate is resolved by app-local overlays. The original monolithic
  link exceeded the 6502 region; a fixed frontend now retains program/variables
  while engine and writer share a bounded code window. See
  [APP_OVERLAYS.md](../sdk/APP_OVERLAYS.md) for layout, header and build gates.
  Measured worst-case stack use remains open.
- Richer INPUT/file channels, higher-dimensional arrays,
  double precision, math functions and source editing commands.
- Single precision is available for the trajectory example. Check its math functions and frame rate on both boards.
- Remaining device extensions: richer graphical layout and further resource formats, richer audio,
  additional device queries. LCD output and read-only RTC functions are available. Core capability/input/SNES/mouse/frame/bitmap/raw PSG
  bindings, validation, cleanup and text restoration are already implemented.
- Ongoing speed, memory and code-size improvement; BASIC remains reported slow.
  Separate historical version-10 measurements from the current format-29 caches.
- Values above 255 bytes remain deferred by user choice;
  raw bank mapping is not an application storage shortcut.
- Random-access channels and broader media/power-failure
  recovery. Existing FAT replacement is not promised to be power-fail atomic.
- Broader cancellation/input coverage, stack high-water/timing measurements, full
  language conformance, actual hardware checks and future-port acceptance.

Existing emulator models suffice for this prototype's console, file reads and
LEDs. Any binding that exposes an unmodeled device feature must link a concrete
item in the [paused emulator backlog](../../emulator/docs/PAUSED.md).

The gw-convert and conversions cases check VAL, STR$, ABS and SGN in direct
commands, stored numeric assignments and conditional branches. The prepared
form retains all four numeric bytes across overlay changes. CHR$ covers bytes
0..255, ASC rejects empty strings and LEN counts embedded NUL.
String comparisons, one-dimensional string arrays and MID$ assignment are implemented. String DATA/READ is implemented for mixed scalar/array targets, with strict types and shared RESTORE state. Larger values and multidimensional arrays remain outside this slice. See BASIC_REFERENCE.md for exact syntax, depth, lifecycle and examples.

Version 10 reduces code-loading overhead through direct DIM/array routing,
no-op preparation avoidance and command-local engine snapshots in inactive
source workspace. It uses no extra bank/catalog slot and preserves source,
array and string limits. Performance numbers and remaining work are recorded
in BASIC_PLAN.md. Deploy the complete matching package; engine layout bounds
are compiled into its frontend. BASICIO binds the shared LED driver callback.

Timed effects accepted on both systems (2026-12-03): EFFECT channel,id selects three shared finite presets, advanced by FRAME. One active effect per session; SOUND on its channel takes over, MUTE/error/exit/Break cancel it. Shared SDK/native consumer and emulator checks are described in [PSG_EFFECTS](../completed/PSG_EFFECTS.md); all four focused hardware checks passed on both CPUs.
