# JRE8BOS BASIC language reference

Reference for the **current integer prototype**, reviewed against
`src/apps/basic/basic.c`, `basic.h`, and `basic_app.c` on 2026-11-25. The shared
engine builds for 65C02 and Z80. Future CPU ports must supply the same app
interfaces and pass the same acceptance checks. This is not a claim of
Microsoft BASIC, QBasic, GW-BASIC, or Commander X16 dialect compatibility.

The [feature matrix](BASIC_COMPATIBILITY.md) separates working, partial and
planned functionality. The [delivery plan](BASIC_PLAN.md) describes the larger
language target. In particular, **floating point, string variables,
arrays, FOR/NEXT and VERA commands are not implemented**.

## Contents

- [Starting and leaving BASIC](#starting-and-leaving-basic)
- [Source syntax and execution](#source-syntax-and-execution)
- [Numbers, variables and expressions](#numbers-variables-and-expressions)
- [Keyword index](#keyword-index)
- [Program and session commands](#program-and-session-commands)
- [Executable statements](#executable-statements)
- [Files and LOAD format](#files-and-load-format)
- [Errors and limits](#errors-and-limits)
- [Examples](#examples)
- [Planned features](#planned-features)
- [Keeping this reference current](#keeping-this-reference-current)

## Starting and leaving BASIC

At the JRE8BOS shell:

```text
BASIC
BASIC BASIC\COUNT.BAS
```

`BASIC` enters interactive mode and displays `Ready` before each input line.
An unnumbered statement executes immediately. A numbered line edits the stored
program. There is no BASIC HELP or keyword-completion command yet.

`BASIC path` loads and runs one ASCII source file, then returns to the shell.
It accepts one filename argument, resolves it through the OS filesystem, and
does not enter interactive mode after finishing. Success returns app status 0;
load/runtime errors return status 1. An invalid argument count displays
`Usage: BASIC [file.bas]` and returns status 1. No filename extension is added.

In interactive mode, enter `BYE` on its own to return to the shell. Its letters
are case-insensitive, but this session command must have no surrounding spaces
or additional text. It cannot appear in a stored program or colon-separated
statement sequence. Interactive exit returns status 0 even if an earlier input
produced an error. `END` and `STOP` end execution, not the interactive session.

The normal build stages `OS/BASIC.COM` and examples in `BASIC/` on each SD tree.
SD staging refreshes the corresponding managed emulator image automatically;
`emulator/run.ps1` also checks for manual staging edits before launch. Reopen
an existing emulator session to use a refreshed image. See the
[build/run guide](../src/apps/basic/README.md).

## Source syntax and execution

In the notation below, square brackets mean optional syntax; braces followed
by `...` mean repetition. These notation characters are not typed literally.

```text
numbered-line  := line-number [statement { : statement }...]
assignment     := [LET] variable = expression
variable       := one letter A through Z
line-number    := decimal integer 1 through 32767
```

Keywords and variable letters are case-insensitive. Text inside quotes retains
its case. Spaces and horizontal tabs separate tokens and can surround operators.
Use a space between a keyword and an identifier or number: `PRINT A`, not
`PRINTA`; `GOTO 20`, not `GOTO20`. Whitespace before the statement after a line
number is optional, though examples include it for readability.

Use `:` between executable statements. A colon inside a quoted PRINT literal
is ordinary text. `REM` consumes the rest of its physical line, including any
colons. Do not put empty statements between colons; a trailing colon is accepted.
There are no continuation lines, statement labels, apostrophe comments, escape
sequences, or multiline strings.

```basic
10 LET A=2:PRINT "VALUE: ";A
20 REM A colon here does not start another statement: PRINT 99
30 END
```

Numbered input inserts or replaces a line. Lines are ordered by their numeric
line numbers, regardless of entry order. Enter a bare line number to delete
that line; deleting a nonexistent line does nothing. Editing checks storage
and line-number limits, but does not validate the statement grammar. Statement
errors are reported when execution reaches the affected line.

`RUN` starts at the lowest line number and clears all numeric variables first.
Execution continues in numeric line order unless a jump, stop, break or error
changes it. Reaching the end of the stored program finishes normally. An empty
program does nothing. After interactive execution, BASIC displays `Ready`.

Ctrl-C is checked through the existing OS input-event API before executable
statements, including loop iterations. It reports `? Break in n` during a
program. Serial and adapter keyboard events use this API. Cancellation is
cooperative; it does not interrupt the middle of a file read or output call.
Unrelated input events polled during execution may be consumed rather than
saved for the next prompt. There is no resume/CONT operation.

## Numbers, variables and expressions

All current numeric values are **signed 16-bit integers**, from -32768 through
32767. Literals are decimal only; there are no decimal fractions, exponent
notation, hexadecimal/binary prefixes, numeric suffixes or Boolean literals.
Use `-32768` to express the minimum value. Positive `32768` is out of range.

There are 26 numeric variables, `A` through `Z`, with no declaration required.
`a` and `A` name the same variable. Names such as `AA`, `A1` and `A$` are not
supported. All variables start at zero when BASIC starts and are reset to zero
by every RUN. Direct assignments persist between input lines. Program edits,
NEW, successful LOAD, END, STOP, break and errors do not clear variables.
Starting another BASIC session creates fresh variables.

| Precedence, highest first | Syntax | Behavior |
| --- | --- | --- |
| Grouping | `(expression)` | Overrides ordinary precedence; nesting is bounded |
| Unary sign | `+value`, `-value` | One optional sign on an atom; use parentheses for additional signs |
| Product | `a*b`, `a/b` | Same precedence, evaluated left to right |
| Sum | `a+b`, `a-b` | Same precedence, evaluated left to right |
| Comparison | `=`, `<>`, `<`, `<=`, `>`, `>=` | One comparison per expression level; returns -1 for true, 0 for false |

Division truncates toward zero: `7/2` is 3; `-7/2` is -3. Division by zero is
an error. Arithmetic overflow is an error rather than wrapping; this includes
`32767+1`, `-(-32768)` and `-32768/-1`. Intermediate results must fit even if
the final mathematical result would fit: `30000+30000-30000` fails.

Chained comparisons such as `A<B<C` are not supported; use a nested condition
or explicit parentheses where appropriate. There are no functions, exponent
operator, integer-division backslash, MOD, AND, OR, NOT or short-circuit Boolean
operators in this profile. A condition treats zero as false and every nonzero
integer as true.

```basic
PRINT 2+3*4
PRINT (2+3)*4
PRINT -7/2
PRINT 2<3
```

The four output lines are `14`, `20`, `-3` and `-1`. Numbers have no implicit
leading/trailing spaces, leading plus sign or leading zeros.

## Keyword index

This is the complete current keyword/session-command inventory. Assignment
without LET and numbered-line editing are also supported syntax.

| Keyword | Syntax | Where it works |
| --- | --- | --- |
| BYE | `BYE` | Exact standalone interactive input; exits to shell |
| NEW | `NEW` | Standalone direct command |
| LIST | `LIST` | Standalone direct command |
| RUN | `RUN` | Standalone direct command |
| LOAD | `LOAD "path"` | Standalone direct command |
| SAVE | `SAVE "path"` | Standalone direct command; creates/replaces an ASCII program file |
| LET | `[LET] A=expression` | Direct execution or stored program |
| PRINT | `PRINT [item { ; item | , item }...] [; | ,]` | Direct execution or stored program |
| REM | `REM [comment]` | Direct execution or stored program |
| GOTO | `GOTO line-number` | Stored program; a direct jump reports Unsupported |
| IF, THEN | `IF expression THEN line-number` | Stored program; a taken direct jump reports Unsupported |
| END | `END` | Direct execution or stored program; stops statement execution |
| STOP | `STOP` | Same current behavior as END |
| LED | `LED index-expression,state-expression` | Direct execution or stored program |

NEW, LIST, RUN, LOAD and SAVE are not executable program statements and cannot
be combined with other commands using colons. LIST ranges, RUN start-line
arguments and LOAD/SAVE option lists are not implemented.

## Program and session commands

### NEW

```basic
NEW
```

Deletes the entire stored program immediately, without confirmation. Numeric
variables and LED state remain unchanged. RUN subsequently clears variables.

### LIST

```basic
LIST
```

Prints every stored line in numeric order. Original keyword/literal case and
stored spacing are retained. There are no line-range, paging, file-output or
renumber options. An empty program produces no listing.

### RUN

```basic
RUN
```

Clears variables, then executes the program from its first line. It does not
clear or reload source, reset LEDs, or accept a starting line number. Errors
and Ctrl-C stop execution and return to interactive input. Starting with
`BASIC file.bas` performs LOAD followed by RUN and then exits to the shell.

### LOAD

```basic
LOAD "BASIC\COUNT.BAS"
```

Replaces the stored program with an ASCII file read through the OS file API.
The filename must be a nonempty double-quoted literal, not a variable or
expression. Paths use the JRE8BOS filesystem/current directory and FAT 8.3
names; the interpreter does not add `.BAS`. A backslash in a path is a literal
path separator, not an escape. A filename cannot contain a double quote.

LOAD does not execute the new program or clear variables. A failed read,
invalid source-record format or size-limit failure preserves the old program.
An empty file successfully loads an empty program. See the exact
[file-format rules](#files-and-load-format).

### SAVE

```basic
SAVE "BASIC\MYPROG.BAS"
```

Writes the whole stored program as ASCII with LF line endings, including its
numbered lines and original stored text. It creates a missing file or replaces
an existing regular writable file without confirmation. Saving after NEW
creates a zero-length file, or truncates an existing file to zero length.
The filename is a nonempty double-quoted literal with the same path rules as
LOAD; no extension is added. SAVE is direct-only and does not append.

Program text, numeric variables and LED state remain unchanged. Syntax errors
report Syntax error. Missing directories, protected/read-only targets, media
and capacity failures report File error. Directory, hidden and system targets
are denied by the shared writer. The runtime filenames BASIC.COM, BASIC.OVL
and FWRITE.OVL are protected from SAVE, regardless of letter case or directory.

The writer builds a new FAT chain before switching an existing directory entry
to it, then releases the old chain. Tested data-write and directory-update
failures preserve the prior file when those writes did not commit. This is
not a power-fail-atomic transaction: partial sector/mirrored-FAT writes, media
removal, or a failure freeing an old chain may require filesystem recovery.
An error does not promise that disk contents are unchanged; the in-memory
program remains available for another SAVE attempt.

Install OS/BASIC.COM, OS/BASIC.OVL and OS/FWRITE.OVL from the same CPU build.
The frontend temporarily swaps code modules to fit the app window. A missing,
incompatible or corrupt writer reports File error and reloads the engine so
the program can still run. If the engine itself cannot be loaded/reloaded,
BASIC prints `BASIC: cannot load OS\BASIC.OVL` and exits with status 1.

In the current emulator, guest writes use the session's volatile SD overlay.
SAVE followed by LOAD works during that session, but closing the emulator
discards those writes. Persistent emulator SD storage is still deferred; on
physical hardware SAVE writes the actual card.

### BYE

```basic
BYE
```

Ends the interactive session. The stored program and variables are lost.
There is no unsaved-program prompt or automatic save. LED state remains as
last set. Type exactly BYE, with any letter case and no surrounding spaces.

## Executable statements

### LET and assignment

```basic
LET A=10
B=A*2+3
```

Evaluates a numeric expression and assigns it to a single-letter variable.
LET is optional. There are no multiple assignments, arrays, string values or
implicit string/number conversions. A failing expression does not assign its
result. Previously completed statements remain effective after an error.

### PRINT

```basic
PRINT
PRINT "HELLO"
PRINT "A=";A
PRINT 1,2,3
PRINT "WAITING";
```

Each item is a numeric expression or a double-quoted text literal. Plain PRINT
outputs a newline. A semicolon separates items without inserting anything;
a comma inserts exactly one space, not a fixed-width tab zone. A trailing
semicolon or comma suppresses the final newline; a trailing comma still
inserts its space. Without a trailing separator, PRINT ends with a newline.

Quoted text supports ordinary printable ASCII, including colons, commas and
semicolons. There is no embedded-quote escape, doubled-quote syntax, string
concatenation operator or string expression. A backslash is printed literally:
`PRINT "A\B"` prints `A\B`. An unterminated literal is a syntax error. PRINT can
already have output earlier items/text before discovering an error; output
is not rolled back. `?` is not an abbreviation for PRINT.

### REM

```basic
10 REM This is a comment
20 A=1:REM Ignore everything after this point: A=99
```

Ignores the rest of the physical line. REM may have no comment text. Comments
occupy program storage. An apostrophe is not a comment introducer.

### GOTO

```basic
GOTO 100
```

Jumps to the start of an existing numbered line in a running program. The
target is a decimal literal from 1 to 32767, not an expression or variable.
Later statements on the originating line do not execute. A missing target
reports `? Missing line in n`, with the originating line number. Direct-mode
GOTO reports Unsupported; it does not start or resume the stored program.

### IF ... THEN

```basic
IF A<5 THEN 20
```

Evaluates the expression. If nonzero, jumps to the literal numbered line;
if zero, continues normally. THEN accepts only a line number, not a statement.
ELSE, multiline IF and Boolean keyword operators are unavailable. The target
must be syntactically valid even when the condition is false. Existence of
the target is checked only when a jump is taken.

**Colon behavior:** with a false condition, subsequent statements on the same
line still execute. With a true condition, the jump skips those statements.
This matters when bringing programs from another BASIC dialect.

```basic
10 IF 0 THEN 90:PRINT "STILL EXECUTED"
20 END
90 PRINT "JUMP TARGET"
```

This prints only `STILL EXECUTED`. A direct IF with a taken jump reports
Unsupported. A false direct IF can execute without a jump, but using IF for
program control belongs in numbered source.

### END and STOP

```basic
END
STOP
```

Both currently stop execution normally and skip later statements, without a
distinct STOP message. In interactive mode, return to Ready and retain program,
variables and device state. In file-execution mode, return to the shell with
success. In direct mode, stop the current statement sequence. There is no
continuation state: CONT is not implemented, and RUN restarts from the first
line with zeroed variables.

### LED: JRE8BOS extension

```basic
LED 1,1
LED 2,0
LED A,B
```

Both arguments are integer expressions. Index 1 or 2 selects a UART MCR-driven
board LED; state 0 means off and 1 means on. Any other index or state produces
`? Range/depth error`. Neither `ALL` nor `ON`/`OFF` is a recognized argument.
The existing shared platform driver preserves unrelated UART MCR bits.

The command has the same meaning on both current CPU boards. If an embedding
host provides no LED callback, the engine reports Unsupported. LED changes
persist after NEW, LOAD, RUN, END, STOP and BYE; programs should explicitly set
their desired final state. LCD, VERA graphics/audio, RTC, SNES, mouse, I2C and
raw memory/port commands are not available as BASIC extensions yet.

## Files and LOAD format

Programs are plain ASCII, not tokenized files. The guest loader accepts printable
ASCII bytes 32..126, horizontal tab, LF and CR; it removes CR before validation,
so use LF or CRLF line endings. A CR-only file does not form separate lines.
NUL, a UTF-8 BOM, other control bytes and non-ASCII text cause a File error.

Each physical source line must:

1. Have a decimal line number from 1 through 32767, optionally preceded by
   spaces/tabs, followed by nonempty statement/comment text.
2. Have a number strictly greater than the previous physical line's number.
   Duplicate and out-of-order numbers are rejected; LOAD does not sort them.
3. Fit within 79 bytes after CR removal, including its number and spacing
   but excluding its LF terminator.

Blank lines and number-only deletion records are invalid in a file. Use
`10 REM` for an intentionally empty/comment line. This differs from interactive
editing, where lines can be entered out of order and bare numbers delete them.
The final LF is optional; when absent, LOAD appends one and it must still fit
the total source limit. An empty file is valid.

LOAD validates record structure and capacity, not every statement's syntax.
For example, `10 INPUT A` can load, but fails with a syntax error when RUN
reaches it because INPUT is not implemented. Successful loading replaces the
whole program; there is no MERGE, partial import or automatic RUN.

Managed emulator images are refreshed from `output/sd/<cpu>` by the build
workflow. BASIC SAVE uses the guest FAT/SD path, independently of that staging
mechanism; it does not expose host filesystem operations. Emulator writes last
only for the current emulator session until persistent SD overlays are added.

## Errors and limits

An error is printed as `? message`, followed by ` in n` when running a numbered
line. Interactive errors return to Ready. File-execution errors return to the
shell with status 1. The displayed messages are:

| Message | Typical cause |
| --- | --- |
| Syntax error | Invalid statement, missing operator/delimiter, unsupported keyword, bad LOAD record ordering/format |
| Range/depth error | Numeric overflow, invalid interactive line/jump number, LED argument range, excessive expression nesting |
| Program full | Stored program or file line exceeds capacity; no room to add final LF |
| Division by zero | `/` has a zero divisor |
| Missing line | A taken jump targets a line absent from the program |
| Break | Ctrl-C received at a statement checkpoint |
| File error | Failed open/read/write, invalid source bytes, missing path, disk/directory full, denied/protected target, invalid writer module, or oversized input file |
| Unsupported | A taken direct-mode jump or a missing device callback in an embedding host |

Some LOAD record-validation failures, including invalid line numbers, are
reported as Syntax error rather than the error used for interactive editing.
Unknown future keywords normally produce Syntax error, not Unsupported.
No user-visible error numbers, ON ERROR handling, ERR/ERL or resumable error
state are implemented.

| Resource | Current limit |
| --- | --- |
| Program source | 511 bytes total, including stored LF terminators; separate trailing NUL uses byte 512 |
| Input/source line | 79 bytes, including line number, spaces and text; LF excluded |
| File-command filename literal | 1..79 bytes internally, additionally constrained by the input line and OS path rules |
| Numeric variables | 26, A..Z |
| Numeric range | -32768..32767 |
| Line numbers | 1..32767 |
| Expression depth | Four nested atom evaluations: up to three surrounding parentheses around a simple value |

For example, `PRINT (((1)))` fits the depth limit; `PRINT ((((1))))` exceeds
it. The console editor itself limits interactive input to 79 bytes; oversized
input is not a way to bypass the program limit. CRLF file bytes are normalized
before counting stored source. A full 511-byte file without a final LF cannot
load because the added LF would exceed capacity.

Edits that exceed capacity and failed LOAD operations preserve the previous
program. Execution is not transactional: already printed text, completed
assignments and LED changes remain after an error. In the current interpreter,
a statement can also perform work before detecting invalid trailing syntax;
correct the source rather than relying on erroneous statements having no effect.
There is no autosave, persistent variable store or recovery of a discarded
interactive session.

## Examples

### Count using a conditional loop

The staged [COUNT.BAS](../assets/basic/COUNT.BAS) is:

```basic
10 REM Portable integer-profile example
20 A=1
30 PRINT "COUNT ";A
40 A=A+1
50 IF A<=5 THEN 30
60 END
```

Run it from the shell with `BASIC BASIC\COUNT.BAS`, or from interactive BASIC
with `LOAD "BASIC\COUNT.BAS"` followed by RUN. Its output is:

```text
COUNT 1
COUNT 2
COUNT 3
COUNT 4
COUNT 5
```

### Edit, replace and delete a line

Enter these interactive inputs one at a time:

```basic
NEW
30 PRINT A
10 A=2
20 A=A*7
LIST
RUN
20 A=A*3
RUN
20
RUN
```

LIST shows lines 10, 20 and 30 in that order. The three RUN commands print
14, 6 and 2 respectively. The bare `20` deletes line 20. This example fits
within the current storage limit.

### Control board LEDs

The staged [LEDS.BAS](../assets/basic/LEDS.BAS) sets LED 1 on and LED 2 off,
then reports those settings. To clear them afterward in interactive mode:

```basic
LED 1,0:LED 2,0
```

### SAVE and reload a program

The staged [PERSIST.BAS](../assets/basic/PERSIST.BAS) provides a small file
round-trip example. Enter these commands at Ready:

```basic
LOAD "BASIC\PERSIST.BAS"
RUN
SAVE "BASIC\COPY.BAS"
NEW
LOAD "BASIC\COPY.BAS"
RUN
```

Both RUN commands print `BASIC FILE ROUND TRIP` and `ANSWER=42`. SAVE is a
direct command, so the `.BAS` file itself does not contain an executable SAVE
statement. Closing the emulator discards the copy until persistent emulator
storage is implemented; exiting/restarting BASIC inside the same emulator
session leaves the saved file available.

## Planned features

These spellings are targets/proposals, not currently accepted syntax:

| Area | Planned or proposed surface |
| --- | --- |
| Larger program storage | Writable banked source storage; file channels and broader recovery behavior |
| Loops and subroutines | FOR/NEXT, GOSUB/RETURN, richer IF/ELSE, structured loops/procedures |
| Input and data | INPUT, INKEY$, DATA/READ/RESTORE |
| Values | Real numbers, strings, arrays/DIM, OPTION BASE, math and string functions |
| Console/graphics | SCREEN, CLS, COLOR, LOCATE, PSET, LINE, CIRCLE |
| VERA resources and access | BLOAD, SPRITE, PALETTE, TILE, VPEEK/VPOKE |
| Sound | SOUND, later PLAY |
| Board devices | LCD CLEAR/LOCATE/PRINT; SNES STICK/STRIG and mouse extensions |
| Files/time/capabilities | FILES, file channels, DATE$/TIME$, RANDOMIZE, SYSINFO$/DEVICE |
| Editing/runtime | Unnumbered structured source, EDIT.COM workflow, error handling, continuation semantics where useful |

Raw PEEK/POKE and INP/OUT semantics have not been chosen; native addresses
cannot have identical device meanings across different CPU maps. Exact names,
argument units, capability behavior and compatibility guarantees for future
features must be specified when implemented. See the
[extension plan](BASIC_PLAN.md#jre8bos-extension-surface).

## Keeping this reference current

Every BASIC functionality change must update this reference and the
[feature matrix](BASIC_COMPATIBILITY.md) in the same change. Document spelling,
syntax, direct/program contexts, argument types/ranges/units, side effects,
errors, resource limits and at least one example. Planned syntax must remain
clearly identified until the shipped guest supports it. A parser permissiveness
or an accidental accepted spelling is not automatically a compatibility promise.

Use the existing language fixtures and both guest builds to verify behavior;
add meaningful cases for changed semantics. Hardware extensions reuse shared
app services and must have emulator coverage or a linked item in the
[paused emulator backlog](../emulator/docs/PAUSED.md). Keep build/run examples,
staged `.BAS` files and this reference aligned as the language grows.
