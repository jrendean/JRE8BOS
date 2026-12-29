# JRE8BOS BASIC language reference

Reference for the **current BASIC implementation**, with hardware checks for the earlier integer release (2026-12-02), reviewed against
the current engine, frontend and private control/device/string/I/O modules,
reviewed 2026-12-02. The shared
engine builds for 65C02 and Z80. Future CPU ports must supply the same app
interfaces and pass the same acceptance checks. This is not a claim of
Microsoft BASIC, QBasic, GW-BASIC, or Commander X16 dialect compatibility.

The [feature matrix](BASIC_COMPATIBILITY.md) separates working, partial and
planned functionality. The [delivery plan](BASIC_PLAN.md) describes the larger
language target. In particular, **double precision remains open**. The core bitmap/PSG bindings are documented below.

## Contents

- [Starting and leaving BASIC](#starting-and-leaving-basic)
- [Source syntax and execution](#source-syntax-and-execution)
- [Numbers, variables and expressions](#numbers-variables-and-expressions)
- [Keyword index](#keyword-index)
- [String functions](#string-functions)
- [Board capabilities](#board-capabilities)
- [Input, timing, graphics and audio](#input-timing-graphics-and-audio)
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
BASIC BASIC\LEARN\COUNT.BAS
```

`BASIC` enters interactive mode and displays `Ready` before each input line.
An unnumbered statement executes immediately. A numbered line edits the stored
program. There is no BASIC HELP or keyword-completion command yet.

`BASIC path` loads and runs one ASCII source file, then returns to the shell.
It accepts one filename argument, resolves it through the OS filesystem, and
does not enter interactive mode after finishing. Success returns app status 0;
load/runtime errors return status 1. An invalid argument count displays
`Usage: BASIC [file.bas]` and returns nonzero status. No filename extension is added.

In interactive mode, enter `BYE` on its own to return to the shell. Its letters
are case-insensitive, but this session command must have no surrounding spaces
or additional text. It cannot appear in a stored program or colon-separated
statement sequence. Interactive exit returns status 0 even if an earlier input
produced an error. `END` and `STOP` end execution, not the interactive session.

The build installs the runtime in `OS`. The [program guide](../../assets/basic/README.md)
covers the three SD directories for examples (`BASIC/LEARN`), hardware demos
(`BASIC/DEMOS`) and regression checks (`BASIC/TESTS`).
Deploy matching `BASIC.COM`, `BASIC.OVL`, `BASICNUM.OVL`, `BASICIO.OVL`, `BASICSTR.OVL`, `BASICMEM.OVL`, `BASICFIL.OVL`, `BASICEXT.OVL`, `BASICRTC.OVL`, `BASICCTL.OVL`, `BASICDEV.OVL`, `FWRITE.OVL` and SYSTEM.BIN (OS ABI
`0x002E` or later), with BASIC format-29 modules and shared FWRITE version 12. Older systems report `BASIC requires OS ABI 002E`.
Startup reserves two 65,535-byte bank objects: one active program and one staging
copy. This requires eight free app banks and two free catalog slots. Allocation
failure reports Program full and returns nonzero status; partial allocations are
released. Executing BASIC code allocates a third object for the working copy,
symbol dictionary and numeric arrays. Strings can allocate one further object.
Peak use is sixteen banks and four catalog slots. BYE, program exit and fatal
overlay recovery release the objects that BASIC owns.

SD staging refreshes the corresponding managed emulator image automatically;
`emulator/run.ps1` also checks for manual staging edits before launch. Reopen
an existing emulator session to use a refreshed image. See the
[build/run guide](../../src/apps/os/basic/README.md).

## Source syntax and execution

In the notation below, square brackets mean optional syntax; braces followed
by `...` mean repetition. These notation characters are not typed literally.

```text
numbered-line  := line-number [statement { : statement }...]
assignment     := [LET] reference = numeric-expression | [LET] string-variable = string-expression
variable       := letter { letter | digit | "." } [ "%" ]
reference      := variable [ ( numeric-expression [ , numeric-expression ] ) ]
string-variable := variable $
line-number    := decimal integer 1 through 32767
```

Keywords and variable letters are case-insensitive. Text inside quotes retains
its case. Spaces and horizontal tabs separate tokens and can surround operators.
Use a space between a keyword and an identifier or number: `PRINT A`, not
`PRINTA`; `GOTO 20`, not `GOTO20`. Whitespace before the statement after a line
number is optional, though examples include it for readability.

Use `:` between executable statements. A colon inside any quoted string literal
is ordinary text. `REM` consumes the rest of its physical line, including any
colons. An apostrophe outside a quoted literal or DATA field also starts a comment.
Do not put empty statements between colons; a trailing colon is accepted.
There are no continuation lines, statement labels, escape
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

`RUN` starts at the lowest line number unless you specify a starting line.
Both forms reset variables and release all arrays and strings.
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

Ordinary numeric scalars and names ending in ! use four-byte single precision.
A decimal point is optional. PRINT displays up to seven significant digits,
with a leading space for nonnegative numbers and a trailing space. For example,
`? 7/2;7\2` prints ` 3.5  3 `. A % variable accepts -32768 through 32767.
Conversion rounds to the nearest integer with ties to even. Range errors leave
the previous destination intact. Integer literals can also use a trailing `%`, hexadecimal `&H` or octal `&O` (a bare
`&` also introduces octal). For example `&HFF` and `&377` are 255. Bit patterns
32768..65535 represent negative integers. `&H8000` is -32768 and `&HFFFF`
is -1. E notation accepts a signed decimal exponent, for example `1.25E2` and `5e-1`.
These source forms apply to code. Quoted text, file input and DATA retain
their original bytes.
Use `-32768` to express the minimum value. Positive `32768` fits a single but is out of range for a % variable.

### SWAP

`SWAP X,Y` exchanges two numeric variables. Either operand may be a
dimensioned array element. For example, `I=1:A(1)=2:SWAP I,A(I)` sets I
to 2 and A(1) to 1. Both references and the statement ending are checked
before the first write. The interpreter attempts to restore the first
value if the bank rejects the second write. SWAP requires two numeric targets of the same precision.

### Numeric names

Names are case insensitive. See [long names and integer suffixes](#long-names-and-integer-suffixes).
Numeric scalars start at zero when BASIC starts and are reset to zero
by RUN, CLEAR, NEW and successful LOAD. Direct assignments persist between
input lines. END, STOP, break and errors retain current scalar values.
Starting another BASIC session creates fresh variables.

There are also 26 numeric slots shared by scalar and array names.
`A` and `A(0)` are distinct values. Arrays require explicit DIM, use one or two
zero-based subscripts and start with zero-filled elements. Array references
work in expressions, assignments, INPUT and READ. Subscripts are checked
integer expressions and contribute to the existing expression-depth limit.
See DIM below for bounds, memory and lifecycle rules.

### String variables and expressions

```basic
A$="Hello"
LET B$=A$+", "+("JRE8BOS"+"!")
PRINT B$
A$=A$+" again"
```

Up to 26 string names can be in use independently of numeric variables.
Append `$` directly to the name, as in `Player.Name$` or `A1$`. Scalars start
empty and require no declaration. String arrays require explicit DIM; comparisons are described below. The eight current
string-related functions are LEN, ASC, VAL, CHR$, STR$, LEFT$, RIGHT$ and MID$.
INPUT and READ accept numeric or string targets. LOAD/SAVE still require
literal filenames; string expressions are not accepted as filenames or prompts.

A string expression contains quoted literals, string variables, CHR$/STR$/LEFT$/RIGHT$/MID$
calls and parenthesized string expressions joined by `+`, evaluated left to right. The existing depth
limit applies: four atom levels, including the innermost operand. There are no
implicit numeric/string conversions; `A$=1`, `PRINT A$+1`, `A="text"` and numeric
use of a string without a comparison gives Type mismatch. Other unsupported operators or malformed names
can give Syntax error. Use PRINT separators to mix numeric and string output:
`PRINT A$;A`, rather than adding the different types.

Each value and intermediate expression is limited to **255 bytes**. Exceeding
that gives String too long; values are never silently truncated. Source still
has the 79-byte line limit, so build longer values by repeated concatenation.
Literals have the same ASCII/quote rules as PRINT: no embedded-quote escape,
Unicode or multiline syntax. Runtime values may contain any byte (including
NUL) generated by CHR$; source files and interactive input retain their ASCII rules. `""` is empty. Literal spaces,
colons, commas and semicolons belong to the string.

Assignment works in direct mode and stored programs, with optional LET. The
whole expression and statement ending must be valid before the destination
changes. `A$=A$+A$` reads the old value throughout evaluation. Overflow, type,
syntax, allocation, cancellation or transfer errors preserve the prior value;
previous completed statements remain effective. PRINT evaluates each string
item before output, but cannot retract earlier items on a later error.

The first nonempty assignment or string DIM lazily reserves one 65,535-byte
bank object (four physical banks and one catalog slot). With both source
stores and the execution workspace active, BASIC uses sixteen banks and all four catalog
slots. Missing capacity gives Out of memory. Scalar slots occupy 13,338 bytes,
followed by a 130-byte string-array directory. Array elements share the remaining
space: each reserves one selector byte and two 256-byte length-prefixed records.
The pool fits **101 array elements total** across all string arrays (including
index zero); a sole `DIM A$(100)` fills that capacity. Strings remain limited to
255 bytes each. Reassignments reuse their two slots and publish a one-byte
selector only after writing the inactive record. No garbage collection is needed.

RUN, NEW, successful LOAD and exit release the string object and restore all
string names to empty. Failed LOAD, source edits, SAVE, END/STOP, break and
runtime errors retain strings. SAVE serializes source only, never live values.
A fresh RUN must execute the assignments that build its strings. String and
array assignments evaluate through BASICSTR and commit through BASICCTL; keep all matching package files available.

### String comparisons

`=`, `<>`, `<`, `<=`, `>` and `>=` compare full string expressions. Comparison
is case-sensitive, lexicographic by **unsigned byte value**, including embedded
NUL. Equal prefixes sort the shorter value first; empty strings compare equal.
Results are integers: -1 for true and 0 for false. They work in PRINT, IF and
integer-expression positions, including bounds and indexes. Mixed string/number
operands give Type mismatch; there is no implicit conversion. Parenthesize a
comparison when using its result in arithmetic. Comparisons and their operands
share the existing four-level expression-depth limit.

```basic
A$="abc":B$="ab"+"c"
PRINT A$=B$;"A"<"a";CHR$(255)>CHR$(0)
N=(A$=B$)+2
IF A$=B$ THEN 100
```

### String arrays

`DIM A$(upper)` declares zero-based, inclusive, initially empty elements.
The bound and subscript are checked integer expressions. `A`, `A()`, `A$`
and `A$()` are four independent names. String elements work everywhere a
string value or assignable string target is allowed: functions, comparisons,
concatenation, assignment, INPUT, READ and MID$ assignment.
Declarations may mix numeric and string arrays, for example `DIM A(2),B$(2)`.
Negative bounds/indexes give Subscript out of range; undeclared arrays give
Array not dimensioned; redeclaration gives Array already dimensioned. Exhausting
the shared 101-element pool gives Out of memory. Earlier declarations in a DIM
list remain if a later declaration fails. RUN/NEW/successful LOAD/exit release
all arrays; edits, SAVE, failed LOAD and runtime errors retain them.

```basic
DIM A$(2)
A$(0)="first":A$(2)=A$(0)+"!"
INPUT "NAME";A$(1)
PRINT LEN(A$(1));A$(2)="first!"
```

### MID$ assignment

`[LET] MID$(target,start[,count])=text` replaces bytes of an existing scalar
or array element. The target must be an assignable string reference, not a
literal or function result. Start is one-based (1..32767); count is 0..32767.
Both accept integer expressions. Omitted count means the RHS byte length.
The actual replacement is limited by count, RHS length and bytes remaining in
the destination. It never inserts, extends or pads. A start beyond the end,
zero count, empty RHS or empty destination leaves the value unchanged. Invalid
start/count gives Range/depth error. The index is resolved once and the RHS
is captured before modifying the old value, so overlap is safe. Parsing,
evaluation, storage and cancellation errors preserve the old destination.

```basic
A$="abcdef"
MID$(A$,2,4)=A$
PRINT A$
REM prints aabcdf
MID$(A$,2)="XY"
REM now aXYcdf, still six bytes
```

### String functions

Names are case-insensitive. String results work in PRINT, assignments,
concatenations and nested calls. Numeric results work everywhere the language
accepts an integer expression: scalar/array assignments, PRINT, IF conditions,
FOR bounds/STEP, DIM bounds, array indices (including INPUT/READ targets), LED
arguments and other function arguments. Literal-only positions, such as GOTO/
GOSUB/RESTORE line numbers and LOAD/SAVE filenames, keep their existing rules.

The complete current function inventory is:

| Function | Syntax | Result |
| --- | --- | --- |
| LEN | `LEN(text)` | Integer byte length, 0..255 |
| ASC | `ASC(text)` | Integer value of the first byte, 0..255; empty text is an error |
| VAL | `VAL(text)` | Signed decimal prefix, including a fraction or E exponent |
| CHR$ | `CHR$(number)` | One byte for an integer 0..255 |
| STR$ | `STR$(number)` | Single precision text with a reserved sign column |
| LEFT$ | `LEFT$(text,count)` | Up to count bytes from the beginning |
| RIGHT$ | `RIGHT$(text,count)` | Up to count bytes from the end |
| MID$ | `MID$(text,start[,count])` | Up to count bytes from a one-based start; omitted count means the remainder |

`text` is a full string expression; `number` is an integer expression.
For LEFT$/RIGHT$/MID$, `start` and `count` are checked signed
16-bit integer expressions; scalars and numeric arrays work. Counts must be
nonnegative. MID$ start must be at least 1; it is deliberately one-based,
unlike the zero-based numeric arrays. Negative counts and start values less
than 1 give Range/depth error. Arithmetic/division/subscript/storage errors in
arguments keep their normal errors. Extra/missing arguments or parentheses
give Syntax error; numeric text or string-valued numeric arguments are invalid.

A zero count returns empty. Counts greater than the remaining length are
clipped; MID$ starting beyond the end returns empty. Empty input stays empty
for valid arguments. These functions use byte positions, not Unicode character
positions, and preserve the selected bytes exactly. They do not modify their
input or allocate another bank object just to evaluate a function. A destination
assignment uses the existing string-store commit rules.

```basic
A$="JRE8BOS"
PRINT LEFT$(A$,3)
PRINT RIGHT$(A$,3)
PRINT MID$(A$,4,2)
PRINT MID$(A$,4)
PRINT RIGHT$(LEFT$(A$,5),2)
B$=LEFT$(A$,3)+" "+MID$(A$,4)
```

The five PRINTs output `JRE`, `BOS`, `8B`, `8BOS` and `8B`; B$ becomes
`JRE 8BOS`. `LEFT$(A$,0)`, `MID$(A$,99)` and `MID$(A$,1,0)` return empty.
MID$ is a function only: `MID$(A$,1)=...` is not an assignment form.

One four-level atom limit covers numeric and string expressions, grouping,
function calls and their arguments. Three substring calls around a variable
fit; four exceed the limit. `N=((LEN(A$)))` fits but `N=(((LEN(A$))))` exceeds
the limit. `LEN(STR$(LEN("abc")))` fits; adding another STR$ around its
innermost literal exceeds the limit. Preparation preserves this same budget.
The 255-byte
limit applies to the complete argument expression and every intermediate,
even if the requested slice is small or empty. Thus LEFT$(A$+A$,1) still gives
String too long if A$+A$ exceeds 255 bytes. A long argument inside a shorter
outer concatenation is valid when every actual intermediate result fits.

Arguments may be reparsed internally to copy only the selected range. Evaluation
is read-only, with cancellation checks; failed assignment retains the old value.
String comparisons, string arrays and MID$ assignment are implemented as documented above.
There are no implicit conversions; use VAL or STR$ explicitly.

#### Length, byte values and conversions

LEN counts bytes, including embedded NUL and control bytes; LEN("") is 0.
ASC returns the first byte as an unsigned integer; extra bytes are ignored.
ASC("") reports Range/depth error. CHR$ accepts 0..255 inclusive; values outside
that range report Range/depth error. It always returns a one-byte string,
including CHR$(0). Thus ASC(CHR$(255)) is 255 and LEN(CHR$(0)) is 1.
These are byte operations, not Unicode/code-point conversions. PRINT emits the
bytes unchanged; control bytes can affect the console rather than show glyphs.

STR$ uses the same seven-significant-digit formatter as PRINT. It puts a
space before a nonnegative value and a minus sign before a negative one.
For example, `"X"+STR$(.25)+"Y"` gives `"X .25Y"`. LCD PRINT accepts
the same fractional values and leaves out console padding.

VAL skips leading spaces and tabs, accepts a sign and converts the numeric
prefix. For example, `VAL(" -1.25 units")` returns -1.25 and `VAL("1E2")`
returns 100. A missing prefix returns zero. Parsing stops at the first unrelated
byte, including a NUL. Conversion uses up to 32 bytes after leading whitespace.
ABS retains the fractional part and SGN tests the unrounded sign of its argument.

All arguments are read-only; an error or cancellation retains the destination's
prior value. Functions do not reserve a value bank solely to return temporary
text. Assigning a nonempty result uses the existing lazy string object and
transactional slot commit. VAL handles the full 255-byte input, including digit
prefixes after long runs of leading spaces, without overwriting an outer
concatenation result.

```basic
A$="JRE8BOS"
N=LEN(A$)
PRINT N;",";ASC(A$)
PRINT CHR$(65);STR$(-32768)
PRINT VAL("  -123tail")
DIM Q(N)
Q(LEN(A$))=ASC("Z")
FOR I=1 TO LEN(A$):PRINT MID$(A$,I,1);:NEXT I
```

Only positions that accept numeric expressions gain numeric functions; GOTO,
GOSUB and RESTORE line numbers and LOAD/SAVE filenames retain their literal-only
syntax. When a statement contains several errors, which error is reported first
is unspecified.

Numeric-function results are prepared transiently when the engine or I/O module
needs them. This does not change the saved source, logical columns or current
values. Each statement is prepared when it is reached, so an earlier assignment
on the same line is visible. Functions inside REM, DATA declarations or skipped
zero-trip loop bodies are not executed by this preparation. Module loading
still contributes to latency; see the BASIC execution-speed TODO.

### Numeric operators

| Precedence, highest first | Syntax | Behavior |
| --- | --- | --- |
| Grouping | `(expression)` | Overrides ordinary precedence; nesting is bounded |
| Unary sign | `+value`, `-value` | One optional sign on an atom; use parentheses for additional signs |
| Product | `a*b`, `a/b` | Same precedence, evaluated left to right |
| Integer division | `a\b` | Truncate toward zero after multiplication and division |
| Remainder | `a MOD b` | Sign follows the dividend |
| Sum | `a+b`, `a-b` | Same precedence, evaluated left to right |
| Comparison | `=`, `<>`, `<`, `<=`, `>`, `>=` | One comparison per expression level; returns -1 for true, 0 for false |

Slash preserves the fraction. For example, `7/2` gives 3.5. Backslash and
MOD first round each operand to signed 16-bit, then truncate the quotient
toward zero. A zero divisor raises Division by zero. For example,
`A=32767+1` stores 32768, while `A%=32767+1` raises a range error.

Chained comparisons such as `A<B<C` are not supported; use a nested condition
or explicit parentheses where appropriate. LEN, ASC and VAL are the current
string-related numeric-result functions; DEVICE queries board capabilities.
Exponentiation and logical AND, OR, NOT, XOR, IMP and EQV
operators are not implemented in this profile. A condition treats zero as false and every nonzero
integer as true.

```basic
PRINT 2+3*4
PRINT (2+3)*4
PRINT -7/2
PRINT 2<3
```

The four values are 14, 20, -3 and -1. The first line contains ` 14 `
including the sign space and trailing space. See [PRINT](#print) for the
rules on padding and comma zones.

## Keyword index

This is the complete current keyword/session-command inventory. Assignment
without LET and numbered-line editing are also supported syntax.

| Keyword | Syntax | Where it works |
| --- | --- | --- |
| BYE | `BYE` | Exact standalone interactive input; exits to shell |
| NEW | `NEW` | Standalone direct command |
| LIST | `LIST [range]` | Direct command, single line or inclusive range |
| RUN | `RUN [line]` | Start at the requested line or the first line |
| CLEAR | `CLEAR` | Reset variables, arrays, control stacks and open files |
| LOAD | `LOAD "path"` | Standalone direct command |
| SAVE | `SAVE "path"` | Standalone direct command; creates/replaces an ASCII program file |
| LET | `[LET] A=numeric-expression` or `[LET] A$=string-expression` | Direct execution or stored program |
| DIM | `DIM A(upper-bound[,upper-bound]) [, B(upper-bound)...]` | Direct execution or stored program; explicit integer arrays |
| PRINT, ? | `PRINT [item { ; item | , item }...] [; | ,]` | Direct execution or stored program |
| REM | `REM [comment]` | Direct execution or stored program |
| GOTO | `GOTO line-number` | Stored program; a direct jump reports Unsupported |
| GOSUB | `GOSUB line-number` | Stored program; calls a subroutine |
| RETURN | `RETURN` | Stored program; returns from the latest GOSUB |
| FOR, TO, STEP | `FOR variable=start TO limit [STEP increment]` | Stored program; single-precision bounds and increment, including negative steps |
| NEXT | `NEXT [variable]` | Stored program; advances the innermost loop |
| INPUT | `INPUT ["prompt";] reference` or `INPUT ["prompt";] A$` | Direct execution or stored program; one number or whole string per line |
| DATA | `DATA literal {, literal}...` | Stored declarations scanned by READ; direct use is a no-op |
| READ | `READ reference {, reference}...` | Direct execution or stored program |
| RESTORE | `RESTORE [line-number]` | Direct execution or stored program; resets the DATA position |
| FILES | `FILES ["directory"]` | Direct/stored; text-console directory listing, current directory by default; see the [file-service contract](completed/FILE_SERVICES.md) |
| OPEN, CLOSE, LINE INPUT | Sequential input and output on #1/#2 | Direct/stored; literal filenames, PRINT # and scalar/string-array input targets |
| RANDOMIZE | `RANDOMIZE seed` | Direct/stored; repeatable random stream, zero maps to one |
| ABS, SGN, INT, FIX, CINT, CSNG, RND | Numeric functions | See numeric functions and seeded-random contracts |
| EOF | `EOF(channel)` | -1 if closed/at end, otherwise 0; channel 1 or 2 |
| IF, THEN, ELSE | `IF expression THEN arm [ELSE arm]` or `IF expression GOTO line [ELSE arm]` | Direct/stored inline statements; jumps require stored source |
| END | `END` | Direct execution or stored program; stops statement execution |
| STOP | `STOP` | Same current behavior as END |
| LED | `LED index-expression,state-expression` | Direct execution or stored program |
| DEVICE, STICK, STRIG, MOUSE | Numeric capability/input queries | See board and media binding contracts below |
| INKEY$ | `INKEY$` or `INKEY$()` | Nonblocking character read |
| POLL, FRAME | `POLL`, `FRAME [count]` | Sample input or wait bounded frame flags |
| SCREEN, CLS, COLOR, PSET, LINE, CIRCLE, PALETTE, TEXT | Bitmap statements | See drawing/text contracts below |
| SPRLOAD, SPRITE | `SPRLOAD "path"[,image]`, `SPRITE x,y[,visible[,slot[,image]]]` | Four images and four logical 16x16 sprite instances; see below |
| SOUND, EFFECT, MUTE | PSG statements | See sound contracts below |

NEW, LIST, RUN, LOAD and SAVE are not executable program statements and cannot
be combined with other commands using colons. LOAD/SAVE option lists are unsupported.

## Program and session commands

### NEW

```basic
NEW
```

Deletes the entire stored program immediately, without confirmation. BASIC
clears numeric variables, releases arrays and strings, and closes files.

### LIST

```basic
LIST
LIST 20
LIST 10-40
LIST -20
LIST 30-
```

With no argument LIST prints every stored line in numeric order. A single
number lists one line. The optional limits on either side of a hyphen are
inclusive. A range with no matching records produces no output. Original keyword/literal case and
stored spacing are retained. There are no paging, file-output or
renumber options. An empty program produces no listing.

### CLEAR

`CLEAR` releases arrays and strings, zeroes numeric scalars, closes files and
clears loop and subroutine stacks. The program remains available. Memory-size
arguments are unsupported.

### RUN

```basic
10 Total%=100
20 PRINT Total%
RUN 20
```

`RUN` clears variables and starts at the first program line. `RUN 20` performs
the same reset and starts at line 20, so this example prints zero. A missing
target reports Missing line. Errors and Ctrl-C stop execution and return to interactive input. Starting with
`BASIC file.bas` performs LOAD followed by RUN and then exits to the shell.

### LOAD

```basic
LOAD "BASIC\LEARN\COUNT.BAS"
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
are denied by the shared writer. The runtime filenames BASIC.COM, BASIC.OVL,
BASICIO.OVL, BASICSTR.OVL, BASICEXT.OVL, BASICRTC.OVL, BASICNUM.OVL and FWRITE.OVL are protected from SAVE, regardless of letter case or directory.

The writer builds a new FAT chain before switching an existing directory entry
to it, then releases the old chain. Tested data-write and directory-update
failures preserve the prior file when those writes did not commit. This is
not a power-fail-atomic transaction: partial sector/mirrored-FAT writes, media
removal, or a failure freeing an old chain may require filesystem recovery.
An error does not promise that disk contents are unchanged; the in-memory
program remains available for another SAVE attempt.

Use the [matching runtime package](#starting-and-leaving-basic) for the target CPU.
The frontend temporarily swaps code modules to fit the app window. A missing,
incompatible or corrupt writer reports File error and reloads the engine so
the program can still run. If the engine itself cannot be loaded/reloaded,
BASIC prints `BASIC: cannot load OS\BASIC.OVL` and exits with nonzero status.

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

Evaluates a numeric expression and assigns it to a scalar or dimensioned array element.
LET is optional. There are no multiple assignments, whole-array assignments or
implicit string/number conversions. String targets use `[LET] A$=string-expression`
with the rules in the string section above. A failing expression does not assign its
result. Previously completed statements remain effective after an error.

### PRINT

A nonnegative number gets a leading space, a negative number
starts with its minus sign, and each number has a trailing space. A comma
moves to the next 14-column zone (columns 1, 15, 29, ...). The console uses
an 80-column logical width and the graphical screen uses 40 cells. A zone
beyond the edge starts on the next row. A final separator suppresses the
newline. Across statements the console tracks PRINT output until the next
interactive Ready prompt. Graphics uses the current LOCATE position and the
existing clipping and cancellation rules. A string can still hold 255 bytes.
Generated padding does not count against its length.

```basic
10 ? "A","B"
20 PRINT 1;-3;0
30 PRINT "LEFT";:PRINT "RIGHT"
```

B starts in column 15 and the second line reads ` 1 -3  0 `.
The last line produces `LEFTRIGHT`.

In direct mode and stored programs, `?` at the start of a statement means
`PRINT`. It takes the same items, ranges and separators, uses the same output
device, and reports the same errors. LIST and SAVE retain the original spelling.
For example, `?"VALUE:";A` works with or without a space after the question mark.

```basic
PRINT
PRINT "HELLO"
PRINT "A=";A
PRINT 1,2,3
PRINT "WAITING";
```

Each item is a numeric expression or a string expression (literal, A$..Z$,
parentheses and + concatenation). Plain PRINT
outputs a newline. A semicolon separates items without inserting anything;
a comma advances to the next print zone. A trailing
semicolon or comma suppresses the final newline; a trailing comma still
advances to the next zone when available. Without a trailing
separator, PRINT ends with a newline.

Quoted text supports ordinary printable ASCII, including colons, commas and
semicolons. There is no embedded-quote escape or doubled-quote syntax.
A backslash is printed literally:
`PRINT "A\B"` prints `A\B`. An unterminated literal is a syntax error. PRINT can
already have output earlier items before discovering an error; a string item
is evaluated completely before its bytes are printed. Output
is not rolled back.

### REM

```basic
10 REM This is a comment
20 A=1:REM Ignore everything after this point: A=99
```

Ignores the rest of the physical line. REM may have no comment text. Comments
occupy program storage. An apostrophe also starts a comment outside quoted text and DATA.

### GOTO

```basic
GOTO 100
```

Jumps to the start of an existing numbered line in a running program. The
target is a decimal literal from 1 to 32767, not an expression or variable.
Later statements on the originating line do not execute. A missing target
reports `? Missing line in n`, with the originating line number. Direct-mode
GOTO reports Unsupported; it does not start or resume the stored program.

### Long names and integer suffixes

```basic
10 Player.Name$="JUNE"
20 Score%=0
30 FOR Round%=1 TO 4
40 Score%=Score%+Round%
50 NEXT Round%
60 PRINT Player.Name$;Score% 'The result is 10
```

Run `BASIC BASIC\LEARN\GWDEMO.BAS`. An identifier starts with a letter. Letters,
digits and periods may follow. The first 40 characters are significant,
ignoring case. Use `%` to declare a signed integer or `$` for a string.
An unsuffixed name still holds an integer, in a different slot from its
`%` form. For example, `Score`, `Score%` and `Score$` have separate values.
Keep keywords separate from names with spaces. An apostrophe introduces a
comment outside strings and DATA. REM comments and quoted text retain their
contents.

BASIC binds up to 26 numeric and 26 string names per session
dictionary. A scalar and its array can share a name. A 27th distinct name
of either class reports Program full. RUN builds a fresh dictionary in source
order. Direct statements after RUN use that dictionary. LIST, SAVE and
numbered edits work on your original text, preserving capitalization,
spacing and comments. BASIC reserves four additional banks and a single
catalog entry on demand. The working copy occupies bytes 0..32767, the
directory occupies 32768..34953 and integer arrays share the remaining
30,581 bytes. The largest lone array is `DIM A%(15288)`. The execution copy shares four banks with the dictionary and numeric
arrays. A direct statement after RUN sees the same arrays. NEW and RUN
discard their contents. BYE and file-mode exit release the extra object.

### GOSUB and RETURN

```basic
10 A=1:GOSUB 100:PRINT A:END
100 A=A+1
110 RETURN
```

This prints `2`. GOSUB accepts an existing literal line number 1..32767,
like GOTO. It saves the position immediately after the call: the next statement
after a colon on the same line, or the following physical line. RETURN takes
no arguments and resumes that saved position. Calls may nest or recurse to
eight levels. Variables are global A..Z; calls do not create local variables,
parameters or return values. Use a variable to pass or return a value.

A missing target reports Missing line at the GOSUB line. RETURN without a
pending call reports RETURN without GOSUB. A ninth pending call reports Control
stack full. Valid direct-mode GOSUB/RETURN report Unsupported; they do not run
or resume a program. Extra arguments or trailing text produce Syntax error.

RETURN discards unfinished FOR and WHILE loops started inside that call and preserves
the caller's loops. NEXT in a subroutine cannot advance a caller's loop. END,
STOP and reaching the end of the source terminate the whole program, including
when inside a subroutine; they do not imply RETURN. Each RUN, error or Ctrl-C
termination discards all control frames. CONT is not implemented.

### ON selection and WHILE loops

```basic
10 A=0
20 WHILE A<3
30 A=A+1
40 ON A GOSUB 100,110,120
50 WEND
60 END
100 PRINT "FIRST":RETURN
110 PRINT "SECOND":RETURN
120 PRINT "LAST":RETURN
```

ON evaluates an integer selector once. GOTO jumps to the selected line and
GOSUB saves the continuation following the entire list. Targets are literal
line numbers. Counting starts at one. Zero and values beyond the list fall
through. Values outside 0..255 give Range/depth error. All entries must parse
but only the selected line must exist. `RETURN 60` pops a call
and continues at line 60. Plain RETURN resumes the saved continuation.

WHILE tests its expression before each iteration. A false result skips to
the statement after the matching WEND. Statements can share a line or span
several numbered lines. The zero-trip scan skips quoted text and REM comments
and tracks nested WHILE statements. WEND closes only the innermost WHILE in
the current call. FOR and WHILE share the eight active loop slots. Use
Ctrl-C to interrupt a running loop. Direct-mode loops report Unsupported.

### FOR ... TO ... STEP and NEXT

```basic
10 FOR I=1 TO 3
20 PRINT I
30 NEXT I
40 FOR J=3 TO 1 STEP -1:PRINT J:NEXT
50 END
```

This prints `1`, `2`, `3`, `3`, `2`, `1`, on separate lines. The loop variable
is a numeric scalar. Ordinary counters keep fractional starts, limits and steps.
For a % counter, the three expressions convert to signed 16-bit values before
entry. The default STEP is 1. A step that converts to zero gives Range/depth
error. The three expressions are evaluated once, left to right, before the
start value is assigned. Subsequent changes to variables used in the limit or
step expressions do not change the captured limit/increment.

Positive steps execute while the loop variable is at most the limit; negative
steps execute while it is at least the limit. A start outside that interval
assigns the start value, skips the body and resumes immediately after the
matching NEXT, including a following colon statement. The skip recognizes
nested FOR/NEXT and ignores quoted text and REM comments; it does not execute
or grammar-check skipped statements. A missing or mismatched closing NEXT for
that skipped loop gives FOR/NEXT error at the originating FOR line.

NEXT adds the captured step to the variable's current value, then tests the
limit. If still inside the interval, execution resumes immediately after FOR.
Otherwise the loop closes and execution continues after NEXT. The variable
retains the value that ended the loop. Assigning the variable in the body is
allowed and changes the value used by the next increment. Addition is checked:
`FOR I%=32767 TO 32767:NEXT I%` gives Range/depth error at NEXT because 32768
exceeds the integer range. An unsuffixed counter can store 32768. Real loops
retain fractional limits and increments, including negative steps. IF and WHILE
take every nonzero value as true, including fractions smaller than one half.

NEXT with no variable selects the innermost active loop in the current call.
An explicit variable must match that loop. NEXT without such a loop, a wrong
variable, or reusing an already active loop variable gives FOR/NEXT error.
This also forbids reusing a caller's active variable in a subroutine. There are
eight active loop frames across all calls; attempting another FOR at that
depth gives Control stack full. A skipped body does not allocate nested frames.
`NEXT I,J`, `EXIT FOR` and direct-mode loops are unavailable; valid direct FOR
or NEXT reports Unsupported. Use one NEXT per loop.

GOTO and IF jumps retain control frames; jumping out of a loop does not close
it. Keep loops balanced, or terminate the whole run with END/STOP. RETURN
unwinds loops local to its call. Reaching the source end also ends the run,
rather than diagnosing every missing NEXT. Statement errors and Ctrl-C clear
both stacks and return to Ready; variables and completed output remain.

### IF ... THEN ... ELSE

In a numbered program, `IF expression GOTO line [ELSE arm]` is the short form
of `IF expression THEN GOTO line [ELSE arm]`. A true result jumps to the
decimal target (1..32767). A false result selects ELSE or skips the rest of
the line. As with GOTO, an invalid executed target reports a syntax, range
or missing-line error and a direct jump reports Unsupported. For example:

```basic
10 IF A=0 GOTO 30 ELSE ? "NONZERO"
20 END
30 ? "ZERO"
```

```basic
IF A<5 THEN PRINT "SMALL":A=A+1 ELSE PRINT "LARGE"
IF A=0 THEN 100 ELSE 200
IF A THEN IF B THEN PRINT "BOTH" ELSE PRINT "ONLY A" ELSE PRINT "NO A"
```

A nonzero condition selects THEN; zero selects ELSE, or skips the rest of the
physical line when ELSE is absent. Each arm contains a line-number jump or
colon-separated statements. ELSE binds to the nearest unmatched IF. Empty
selected arms and standalone ELSE report Syntax error.

**Changed colon behavior:** `IF 0 THEN 90:PRINT "SKIPPED"` skips PRINT too.
Colons stay inside an arm through the physical line. Put unconditional work on
the next numbered line. A reached ELSE skips the rest of the line. REM consumes
the rest of its physical line, including ELSE. Quoted keywords are data.
Skipped arms are scanned for nesting without evaluating expressions, assigning
values, probing devices or checking target existence; unreached malformed
statements need not report errors.

Inline statements work in direct and stored mode. Taken line-number jumps
require stored source and a target in 1..32767; direct jumps report Unsupported.
GOSUB returns to the next selected statement, or the next physical line at an
ELSE boundary. FOR/NEXT can appear in arms; DATA declarations are scanned in
both arms regardless of condition. Multiline IF, END IF and Boolean keyword
operators remain future work.

Run `BASIC BASIC\TESTS\BRANCH.BAS`. It prints RETURN OK, SKIP OK, NEST OK, STRING OK,
FIRST, SECOND and BRANCH COMPLETE. No interaction is required.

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

### DIM and array references

```basic
10 DIM A(10),B(2+1)
20 FOR I=0 TO 10:A(I)=I*I:NEXT I
30 PRINT A(0);",";A(10)
```

DIM takes one or more array names, each with an upper-bound
integer expression in parentheses. `DIM A(10)` creates eleven elements indexed
0..10; `DIM A(0)` creates one. Bounds are evaluated once, left to right, when
each declaration executes. Every new element is zero. The scalar with the
same letter is unaffected. Numeric arrays also accept two bounds. For example,
`DIM Scores%(2,3)` creates 12 cells. The first upper bound can be 0..127
and the second 0..255. Both are inclusive. Budget two header bytes plus
two bytes per % cell or four bytes per single-precision cell. String arrays take one bound. No implicit DIM, OPTION
BASE, ERASE, REDIM or whole-array assignments are implemented. String DIM uses the separate pool described under String arrays.

An already dimensioned name gives Array already dimensioned and preserves its
contents. Negative bounds give Subscript out of range. All numeric arrays share 30,581 bytes. With one array the largest inclusive
bound is 15,288 for % elements or 7,643 for single-precision elements.
Each declaration commits independently. A failed initialization leaves earlier
arrays available. Unavailable banks/catalog slots
are reported as Out of memory; pre-existing objects are retained.

`A(index)` requires DIM and an integer index in 0..its declared upper bound.
An undeclared name gives Array not dimensioned; an out-of-bounds index gives
Subscript out of range. Arithmetic errors inside a bound/index retain their
normal error. Indices can use variables and other array values, subject to
the expression-depth limit. Assignment evaluates its target index once before
the right-hand expression. FOR counters remain scalar letters, although loop
bounds and STEP expressions can read array elements.

RUN, NEW, successful LOAD and leaving BASIC release all arrays. A program must
execute its DIM declarations on each RUN. Failed LOAD, direct assignments,
program edits, SAVE, END/STOP, break and errors retain existing arrays and
completed element assignments. SAVE serializes program text, not array values;
direct-mode DIM is not saved as a source declaration. Bank-transfer failures
give File error. No array operation exposes a bank-window pointer.

### INPUT

```basic
10 INPUT "FIRST";A
20 INPUT B
30 PRINT A+B
```

INPUT accepts one numeric scalar, numeric array element or string variable A$..Z$,
optionally preceded by a quoted prompt
and semicolon. It works in direct mode, interactive RUN and `BASIC file.bas`.
The prompt text is printed literally, followed by `? `; without a custom prompt
only `? ` is printed. A colon in the prompt is ordinary text. Prompt escapes,
INPUT lists and numeric INPUT file channels are not implemented. Read text records with LINE INPUT #n,A$; see the file-channel section below.

For a numeric target, enter one decimal number, optionally with a fraction and E exponent. An optional `+` or `-` must touch
the first digit or decimal point. Surrounding spaces/tabs are allowed. Empty lines, expressions
such as `1+2`, multiple comma-separated values and out-of-range
numbers are invalid. BASIC prints `? Redo from start`, repeats the prompt and
waits again. The variable changes only after a valid complete line.

For a string target, the entire entered line becomes the value, up to 255
bytes. Empty input is valid and stores an empty string. Spaces (including
leading/trailing ones), tabs, commas, quotes, colons and punctuation are
preserved literally. Quotes are not stripped and commas do not split fields;
there is no expression evaluation or numeric conversion of the entered text.
For example, entering `  Ada, "J"  ` into `INPUT A$` stores those exact bytes.

Input is echoed. Backspace/Delete erase the preceding buffered byte; Ctrl-U
clears the line. Arrow/history editing is unavailable. CR or LF submits the
line; a pending LF following a CR is ignored by the next INPUT, including when
switching between numeric and string targets. Numeric input buffers at most
79 bytes; string input buffers at most 255. Typing beyond the applicable
limit marks the whole line invalid until Enter or Ctrl-U, even if subsequent
backspaces shorten it. Enter then prints `? Redo from start` and repeats the
prompt, preserving the old value. Ctrl-U clears the overflow condition so
editing may restart without submitting. Input accepts printable ASCII bytes
and tabs; other control bytes are ignored except these editing/submission keys.

Ctrl-C cancels INPUT with Break at the INPUT line and retains the old value;
active loop/call stacks are discarded as for any run error. Other polled input
events may be consumed. Buffered characters from the cancelled INPUT are
discarded so they cannot prefix the next entry. Wait for the prompt before entering a value. String
storage is committed only after a complete accepted line, using the same
inactive-slot/selector mechanism as string assignment. Allocation failure
reports Out of memory; storage transfer failure reports File error; both
preserve an existing value. A first empty string input needs no allocation.

Cancellation check on hardware: set `A$="kept"`, run `INPUT A$`, type `changed`
and press Ctrl-C. `PRINT A$` must still show `kept`. Run `INPUT A$` again and
enter `new`: `PRINT A$` must show exactly `new`, without the cancelled prefix.

Syntax is validated before prompting. Missing input support on an embedding
host gives Unsupported. INPUT uses the normal keyboard/serial event path,
without interrupts. A missing/corrupt I/O module gives File error; failure to
restore the engine is fatal as documented under the overlay contract.
An array index is evaluated and checked once before the prompt, including
before any retry. Cancellation retains the old element value.

### DATA, READ and RESTORE

```basic
10 READ A,B:PRINT A;",";B
20 RESTORE 100:READ C:PRINT C
30 END
100 DATA 3,-2,7,10
```

This prints `3,-2` and `3`. DATA holds a comma-separated list of decimal numbers (including fractions and E exponents) or quoted string literals, including `""`.
Numeric signs must be adjacent; surrounding spaces/tabs are ignored. Spaces,
commas, colons and THEN/ELSE inside quotes are retained literally. Bare words,
expressions, variables, quote escapes and empty unquoted fields are
unavailable. Each declaration still fits the 79-character source line limit;
this does not increase the 255-byte string capacity. A declaration can follow
another statement after a colon;
REM comments and quoted text elsewhere do not introduce DATA. Executing DATA
has no side effect. Its values are validated when READ reaches them, so unused
malformed DATA is not necessarily diagnosed by RUN or LOAD.

READ scans stored source in increasing line/statement order, independently of
execution flow. DATA after END or in uncalled/skipped code is still available.
READ accepts mixed numeric/string scalar and array-element destinations. It resolves and validates the entire
destination list before consuming data, then consumes and assigns left to right.
Repeated destinations are allowed. A later failure retains earlier assignments
and consumed values; READ is not transactional. All array indices are captured
before assigning the first value: `READ I,A(I)` uses the entry value of I for
the array destination, even if READ subsequently changes scalar I.
Missing/exhausted values give
Out of DATA, and a selected malformed/out-of-range value gives Bad DATA at the
READ line. A trailing comma is an empty next field, diagnosed if READ reaches
it. Malformed literals and type mismatches do not consume the selected field.
Quoted literals require a string target and numeric literals require a numeric
target; there is no implicit conversion. A mismatch gives Type mismatch.
String commits reuse assignment/INPUT storage: a failed write preserves the old
value, but the successfully parsed item has already been consumed, matching
numeric store-failure semantics. Earlier assignments remain visible.

RESTORE without an argument resets scanning to the start of the program.
`RESTORE line-number` starts at an existing literal line 1..32767; READ then
uses the first DATA at or after that line, even if the line itself has no DATA.
An expression is not accepted. Invalid numeric range gives Range/depth error;
a missing line gives Missing line and preserves the old DATA position.

RUN, NEW, successful LOAD and successful edits reset the DATA position. Failed
edits/LOAD preserve it. RETURN, END/STOP, execution errors and direct statements
otherwise retain the position; another RUN resets it. SAVE retains the live
position across module switches but serializes only ASCII source. Direct READ
uses the stored program's DATA; direct DATA does not add a declaration. Reading
an empty program gives Out of DATA. Bank-read failures give File error and a
Ctrl-C checkpoint during scanning gives Break.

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
their desired final state.

### Character LCD

```basic
10 LCD CLEAR
20 LCD PRINT "STATUS"
30 LCD LOCATE 0,1
40 LCD PRINT -7
```

The first LCD operation in a BASIC session initializes the 20-column,
four-row character display. Later statements preserve the cursor and contents
across overlay changes. `LCD CLEAR` erases all rows and returns the cursor
to the top left. `LCD LOCATE x,y` accepts zero-based column 0..19 and row
0..3. Out-of-bounds positions raise Range/depth error.

`LCD PRINT expression` writes one integer in decimal or one string as raw
display bytes, including zero. The driver wraps to the next logical row
and from the bottom right to the top left. Use another LCD PRINT to append
at the current cursor. Console PRINT and bitmap LOCATE have independent
cursors. Parsing and evaluation complete before any display writes. A busy
flag stuck high ends the operation with File error. An interruption during
output can leave a partial message. The next access after a timeout retries
initialization. Run `BASIC BASIC\DEMOS\LCD.BAS` to check row order and alignment.

### Reading the clock

Run `BASIC BASIC\DEMOS\CLOCK.BAS` on a board with a running RTC and a character LCD.

```basic
10 PRINT DATE$;" ";TIME$
20 A$=RIGHT$(DATE$,4)
30 LCD LOCATE 0,1
40 LCD PRINT LEFT$(TIME$,5)
```

DATE$ returns ten bytes in `MM-DD-YYYY` order. TIME$ returns eight in
`HH:MM:SS` order on a 24-hour clock. The same snapshot supplies both values
in a PRINT statement. Each following statement can read a newer value. Both
profiles support substring functions, comparisons and assignments from the
clock. The functions are read-only. Use the OS DATE command to set the RTC.

The shared MCP7940N reader validates the clock before returning data. An
absent, stopped or invalid clock reports Unsupported. BASIC can continue
executing other commands. The board with no RTC can run programs that omit
these functions. A missing or incompatible BASICRTC.OVL reports File error.

## Files and LOAD format

### Sequential files

```basic
10 OPEN "BASIC/TESTS/READONE.TXT" FOR INPUT AS #1
20 IF EOF(1) THEN 50
30 LINE INPUT #1,A$:PRINT A$
40 GOTO 20
50 CLOSE #1
```

OPEN accepts a literal path of 1 to 31 bytes, FOR INPUT, FOR OUTPUT or FOR APPEND, and
AS #1 or AS #2. Both OPEN and CLOSE accept the number with or without `#`.
CLOSE #n closes one channel. CLOSE closes both. An occupied
channel gives File error. One channel at a time can be open for output.

```basic
10 A$="sample"
20 OPEN "SAMPLE.TXT" FOR OUTPUT AS #1
30 PRINT #1,A$;1.25
40 CLOSE #1
50 OPEN "SAMPLE.TXT" FOR INPUT AS #1
60 LINE INPUT #1,B$:PRINT B$
70 CLOSE #1
```

PRINT #n writes unquoted strings, signed numeric spacing and 14-column
comma zones. A trailing semicolon continues the record. A completed line
ends with CR and LF. CLOSE and normal program completion publish the file
through the SAVE writer. The same protected filenames and media rules apply.
A break or runtime error discards the open draft. A write failure at CLOSE reports File error. While writing, 8 KiB of the numeric array pool holds the draft
and its 32-byte path, leaving room for 8,160 output bytes. OPEN checks existing
arrays for overlap and DIM respects the temporary limit. Longer files,
random access and computed paths remain open work.

`FOR APPEND` creates a missing file or copies the existing bytes into the
same bounded draft. The old and new data together must fit in 8,160 bytes.
No newline is inserted before the first appended item. A read failure,
interruption or capacity error discards the draft before publication.
Run this twice to produce two lines.

    10 OPEN "LOG.TXT" FOR APPEND AS #2
    20 PRINT #2,"CHECK COMPLETE"
    30 CLOSE #2

LINE INPUT #n,A$ reads one whole record into a scalar string or string-array
element. CR, LF and CRLF terminate records; blank records and a final record
without a terminator are valid. Terminators are excluded; other bytes, including
NUL, are retained. The limit is 255 bytes. A longer record gives String too long;
reading a closed channel or past EOF gives File error. The previous destination
value survives these errors and invalid targets. This is separate from the
ASCII numbered-source rules for LOAD below.

EOF(n) returns -1 when no next record remains or the channel is closed, otherwise
0. Its numeric argument must be 1 or 2. OPEN and each successful read prime a
64-byte shared reader, so repeated EOF calls do not advance the file or read SD.
Check EOF before reading; an empty file has EOF=-1 immediately after OPEN.

RUN, NEW, successful LOAD, END/STOP, program fallthrough, errors, Ctrl-C and exit
close owned channels. Failed LOAD also closes them while retaining the existing
program and variables. Ordinary direct statements preserve open channels.
Errors cannot restore file bytes already consumed before a later string commit
failure. No additional application bank or catalog slot is allocated for readers.

From the root run `BASIC BASIC/TESTS/READCHK.BAS`. The program reads
`BASIC/TESTS/READONE.TXT` and `BASIC/TESTS/READTWO.TXT` without keyboard input.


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
For example, `10 WHILE A<` can load, but RUN reports a syntax error on that line. Successful loading replaces the
whole program; there is no MERGE, partial import or automatic RUN.

Managed emulator images are refreshed from `output/sd/<cpu>` by the build
workflow. BASIC SAVE uses the guest FAT/SD path, independently of that staging
mechanism; it does not expose host filesystem operations. Emulator writes last
only for the current emulator session until persistent SD overlays are added.

## Errors and limits

An error is printed as `? message`, followed by ` in n` when running a numbered
line. Interactive errors return to Ready. File-execution errors return to the
shell with nonzero status. The displayed messages are:

| Message | Typical cause |
| --- | --- |
| Syntax error | Invalid statement, missing operator/delimiter, unsupported keyword, bad LOAD record ordering/format |
| Range/depth error | Numeric overflow, invalid interactive line/jump number, LED argument range, excessive expression nesting |
| Program full | Stored program or file line exceeds capacity; no room to add final LF; unavailable startup banks/catalog slots |
| Division by zero | `/` has a zero divisor |
| Missing line | A taken jump targets a line absent from the program |
| Break | Ctrl-C received at a statement checkpoint |
| File error | Failed open/read/write, invalid source bytes, missing path, disk/directory full, denied/protected target, invalid writer module, or oversized input file |
| Unsupported | Direct-mode jump, GOSUB/RETURN or FOR/NEXT; a missing device callback in an embedding host |
| WHILE/WEND error | Missing terminator during a zero-trip scan, unmatched WEND or WEND across a call or FOR boundary |
| FOR/NEXT error | NEXT has no loop in the current call, wrong/reused active variable, or skipped FOR has no matching NEXT |
| RETURN without GOSUB | RETURN has no pending call |
| Control stack full | More than eight active FOR loops or eight pending GOSUB calls |
| Out of DATA | READ reaches the end of available stored DATA |
| Bad DATA | READ selects an invalid, empty or out-of-range DATA item |
| Array not dimensioned | An array reference has no executed DIM declaration |
| Subscript out of range | A negative DIM bound or an index outside 0..the declared bound |
| Array already dimensioned | A second DIM for the same array in the current run/session |
| Out of memory | Insufficient array pool, app banks or catalog slots, including string-store allocation |
| Type mismatch | String used in a numeric expression, numeric operand in a string expression, or DATA/READ type mismatch |
| String too long | A string expression or intermediate concatenation exceeds 255 bytes |
| Frame timeout | VERA frame status did not advance within the bounded poll budget |

Some LOAD record-validation failures, including invalid line numbers, are
reported as Syntax error rather than the error used for interactive editing.
Unknown future keywords normally produce Syntax error, not Unsupported.
No user-visible error numbers, ON ERROR handling, ERR/ERL or resumable error
state are implemented.

| Resource | Current limit |
| --- | --- |
| Program source | 32,767 bytes total, including stored LF terminators, in a 32 KiB bank object |
| Input/source line | 79 bytes, including line number, spaces and text; LF excluded |
| File-command filename literal | 1..79 bytes internally, additionally constrained by the input line and OS path rules |
| Numeric variables | 26 numeric name slots |
| Numeric range | -32768..32767 |
| Line numbers | 1..32767 |
| Expression depth | Four nested atom evaluations: up to three surrounding parentheses around a simple value |
| Active FOR loops | Eight total across all calls; each uses a different variable |
| Pending GOSUB calls | Eight; recursive calls count toward the same limit |
| INPUT response | One signed decimal number (79 characters) or string (255 bytes) |
| Integer arrays | 26 names; shared 30,581-byte pool; maximum single upper bound 15,288 |
| String values | 26 scalars plus DIM string arrays; 255 bytes per value; 65,535-byte object occupying four banks; 101 array elements total |

For example, `PRINT (((1)))` fits the depth limit; `PRINT ((((1))))` exceeds
it. The console editor itself limits interactive input to 79 bytes; oversized
input is not a way to bypass the program limit. CRLF file bytes are normalized
before counting stored source. A full 32,767-byte file without a final LF cannot
load because the added LF would exceed capacity.

Edits that exceed capacity and failed LOAD operations preserve the previous
program. Edits and LOAD build the spare bank object, then swap it with the
active object after success. SAVE streams the active object through bounded
buffers; no flat 32 KiB copy is needed. NEW keeps both allocations for reuse;
leaving BASIC releases them. A bank-transfer failure reports File error.
Execution is not transactional: already printed text, completed
assignments and LED changes remain after an error. In the current interpreter,
a statement can also perform work before detecting invalid trailing syntax;
correct the source rather than relying on erroneous statements having no effect.
There is no autosave, persistent variable store or recovery of a discarded
interactive session.

## Examples

### Count using a conditional loop

The staged [COUNT.BAS](../../assets/basic/LEARN/COUNT.BAS) is:

```basic
10 REM Count from one through five
20 A=1
30 PRINT "COUNT";A
40 A=A+1
50 IF A<=5 THEN 30
60 END
```

Run it from the shell with `BASIC BASIC\LEARN\COUNT.BAS`, or from interactive BASIC
with `LOAD "BASIC\LEARN\COUNT.BAS"` followed by RUN. Its output is:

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

The staged [LEDS.BAS](../../assets/basic/DEMOS/LEDS.BAS) sets LED 1 on and LED 2 off,
then reports those settings. To clear them afterward in interactive mode:

```basic
LED 1,0:LED 2,0
```

### SAVE and reload a program

The staged [PERSIST.BAS](../../assets/basic/LEARN/PERSIST.BAS) provides a small file
round-trip example. Enter these commands at Ready:

```basic
LOAD "BASIC\LEARN\PERSIST.BAS"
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

### Larger programs

The staged [TABLE.BAS](../../assets/basic/LEARN/TABLE.BAS) exceeds the original 511-byte
limit and prints integers 1..12 with their squares and cubes. Run
`BASIC BASIC\LEARN\TABLE.BAS`, or LOAD it at Ready and SAVE a copy to exercise the
banked source store. No new language keywords are needed for larger programs.

### Nested loops and subroutines

The staged [FLOW.BAS](../../assets/basic/LEARN/FLOW.BAS) uses nested positive/negative
loops, GOSUB/RETURN and a zero-iteration loop. Run `BASIC BASIC\LEARN\FLOW.BAS`.
It prints `TOTAL= 36 `, `SUBROUTINE RETURNED`, and `FLOW COMPLETE`. It must not
print `SKIP FAILED`. LOAD/SAVE preserve the ordinary ASCII syntax and do not
serialize live control stacks.

### Input and stored data

[INPUT.BAS](../../assets/basic/LEARN/INPUT.BAS) asks for two integers and prints their
checked sum. [DATA.BAS](../../assets/basic/LEARN/DATA.BAS) sums four stored values, then
uses RESTORE to reread the first two. Run `BASIC BASIC\LEARN\INPUT.BAS` or
`BASIC BASIC\LEARN\DATA.BAS`. The DATA example prints `DATA SUM= 18 ` and
`FIRST= 3 , SECOND=-2 `. Use % variables to check the signed integer range on entry.

[INPUTSTR.BAS](../../assets/basic/LEARN/INPUTSTR.BAS) asks for a name and city as text.
Run `BASIC BASIC\LEARN\INPUTSTR.BAS`; entering `Grace` and `Zurich` prints
`HELLO, Grace` and `CITY=Zurich`. Quotes, commas and leading/trailing spaces
in either answer are retained as entered.

### Integer arrays

[ARRAYS.BAS](../../assets/basic/LEARN/ARRAYS.BAS) fills an array using READ and sums it
with FOR/NEXT. Run `BASIC BASIC\LEARN\ARRAYS.BAS`. It prints `ARRAY SUM= 21 `,
`ENDS= 1 , 6 ` and `SCALAR A= 99 `. SAVE stores source only; live array contents are
not serialized, and RUN starts with no dimensioned arrays.

### Strings

[STRINGS.BAS](../../assets/basic/LEARN/STRINGS.BAS) builds a greeting in a loop and
shows that A, A(0) and A$ are independent. Run `BASIC BASIC\LEARN\STRINGS.BAS`.
It prints `Hello, JRE8BOS!!!` and `INDEPENDENT=7,8,JRE8BOS`. Repeated RUNs
produce the same output because string values reset before execution.

### Substring functions

[STRFUNC.BAS](../../assets/basic/LEARN/STRFUNC.BAS) demonstrates all three functions,
including nesting and concatenation. Run `BASIC BASIC\LEARN\STRFUNC.BAS`. It prints
`LEFT=JRE`, `RIGHT=BOS`, `MIDDLE=8B`, `TAIL=8BOS`, `NESTED=8B` and `JRE 8BOS`.
The same source supports LOAD/SAVE and repeated execution on both CPUs.

### All string-related functions

[STRALL.BAS](../../assets/basic/TESTS/STRALL.BAS) combines the substring and conversion
functions, including numeric results in assignments, DIM/array indices, FOR and
IF. Run `BASIC BASIC\TESTS\STRALL.BAS`. It prints LEN=7, ASC=74, CHR=A, STR=-32768,
VAL=-123, ARRAY=90, SUM=509 and FUNCTIONS OK. SAVE/LOAD preserve the function
calls as ordinary ASCII source.

## Numeric functions and seeded random numbers

FIX(x) truncates toward zero. INT(x) rounds down. For example, FIX(-2.75)
returns -2 and INT(-2.75) returns -3. Both preserve whole values beyond the
16-bit integer range. CINT(x) rounds to the nearest integer with ties to even,
then checks -32768 through 32767. CSNG(x) retains a single-precision value.

ABS(n) returns the magnitude. ABS(-32768) yields 32768. SGN(n)
returns -1, 0 or 1. The infix remainder has the dividend's sign.
A zero divisor raises Division by zero. -32768 MOD -1 returns zero. Use `A\B` for integer division and
`A MOD B` for the signed remainder. For example, `PRINT -7\2;-7 MOD 2`
prints -3 and -1. From high to low, precedence is multiplication and slash,
backslash, MOD, addition and subtraction, then comparison. Same-level chains
associate to the left. A zero divisor raises Division by zero. The quotient
of -32768 and -1 raises a range error. Its remainder is zero.
Use / for a fractional quotient.

RANDOMIZE seed accepts a signed 16-bit integer expression and restarts the
random stream. Seed bits are interpreted as a 16-bit value; zero maps to one.
RND and RND(x) with a positive x advance the stream and return a
single-precision fraction in [0,1). RND(0) repeats the last sample.
A negative value restarts a deterministic sequence based on its single-precision
bits. Use `INT(RND*limit)` for integer coordinates. The argument rules follow the
[GW-BASIC RND entry](https://gw-basic.netlify.app/files/tuts/gw-man/rnd).

The board generator has 65,535 nonzero states. Its result is the state divided
by 65,536. BASIC starts at seed one and RUN, NEW and LOAD retain the stream.
Use RANDOMIZE explicitly for repeatable runs. Both CPU ports use the same sequence.
The string evaluator samples each RND once per item, including
when measuring STR$ and then copying it. Source records and saved text keep
the original spelling.

```basic
10 RANDOMIZE 12345
20 A=INT(RND*320):B=INT(RND*240)
30 PRINT ABS(-20);SGN(-20);-7 MOD 3;A;B
```

Run BASIC BASIC/TESTS/MATHCHK.BAS for three PASS lines and MATH CHECK COMPLETE.
No interaction is required. See [math validation](completed/MATH_HELPERS.md).

## Board capabilities

`DEVICE(selector)` returns -1 when the shared board profile declares the
capability, otherwise 0. Use selectors 0..6; other values report Range/depth
error. These are wiring declarations, not attachment or successful-operation
probes. A disconnected LCD or controller does not change the declaration.

| Selector | Capability |
| --- | --- |
| 0 | VERA graphics |
| 1 | Input adapter |
| 2 | Banked storage |
| 3 | LCD interface |
| 4 | LEDs |
| 5 | VERA PSG interface |
| 6 | VERA frame polling |

Both current CPU profiles declare all seven; an unknown profile returns 0.
VERA revision/FX support, LCD geometry and audible audio are not inferred.
The selector may be an integer expression and uses the existing nesting limit.
Write the function name immediately before `(`, as in `A=DEVICE(0)`.

```text
PRINT DEVICE(0)
A=3*DEVICE(0)+2:PRINT A
```

The first prints -1 and the second also prints -1 on either current board.
Run `BASIC BASIC\DEMOS\CAPS.BAS` from the shell for the complete capability example.
LOAD/SAVE preserve the ordinary ASCII function calls. No OS ABI change or
firmware update is required; deploy the matching generated BASIC modules.

## Input, timing, graphics and audio

These app-linked bindings use the same C input, frame, graphics-session and PSG
services as GAME. Install the complete matching format-29 package: BASIC.COM,
BASIC.OVL, BASICCTL.OVL, BASICDEV.OVL, BASICIO.OVL, BASICSTR.OVL, BASICMEM.OVL, BASICFIL.OVL, BASICEXT.OVL, BASICRTC.OVL, BASICNUM.OVL and FWRITE.OVL. No ROM, resident OS or ATtiny update is required.

### Keyboard and sampled input

`INKEY$` (also `INKEY$()`) returns one queued keyboard/serial character or an
empty string immediately. Each source occurrence samples once per statement,
including when string sizing, substring extraction or comparison reparses it.
Separate occurrences can consume separate characters. Ctrl-C breaks execution.
It returns character events; raw scan codes and navigation events are not
converted into an invented terminal escape sequence.

`POLL` begins a new sample and dispatches at most 2048 events through the
shared retained-input state. A loss clears stale controls, but POLL continues
its bounded batch and accepts valid events after that marker; MOUSE(4) stays 1
for the sample. Queries return that sample until the next POLL.
Loss detected while capturing a batch is delivered before fresh retained events
from that batch. A retained-bank read failure also reports loss in the current
POLL sample, rather than leaving old controls visible until the next POLL.
In `BASIC BASIC/DEMOS/CONTROLS.BAS`, Space reports the last sampled buttons and the
loss count; recovery can retain a fresh button state even in a sample reporting
loss. Lost historical movement/click edges cannot be reconstructed. Deliberate
overflow and bank faults are automated checks, not required manual demo steps.
The 6502 retains up to 2047 events between samples in existing banked storage;
Z80 coalesces relative mouse motion and retains 31 other events. These are
bounded buffers, so sufficiently long intervals without POLL can report loss.
Adapter capture continues while POLL drains a backlog and between module/cache
transfer chunks. Mouse deltas use the shared signed, saturating sample totals.
Keyboard characters remain available to INKEY$ or INPUT. Statement cancellation
continues collecting bounded input queues rather than discarding characters.

| Query | Result |
| --- | --- |
| `STICK(port)` | Ports 1..4; direction bits 1=up, 2=down, 4=left, 8=right |
| `STRIG(port)` | Held SNES buttons in native bit positions: B=1, Y=2, Select=4, Start=8, A=256, X=512, L=1024, R=2048 |
| `MOUSE(0)` | Accumulated X movement; positive right |
| `MOUSE(1)` | Accumulated Y movement; positive up |
| `MOUSE(2)` | Accumulated signed wheel movement |
| `MOUSE(3)` | Held buttons: left=1, right=2, middle=4 |
| `MOUSE(4)` | 1 if the last sample reported input loss, otherwise 0 |

Invalid selectors report Range/depth error. Unobserved controllers start at
zero; this is not a presence probe. Mouse deltas reset on POLL, held state
persists, and loss resets stale controls. Queues and relative accumulators are
bounded; polling does not promise a particular rate on either CPU.
Run `BASIC BASIC\DEMOS\CONTROLS.BAS`. Move slowly, scroll, or hold a mouse or SNES-port-1 button, then press Space for a labelled report. Movement and wheel totals accumulate; movement samples also count nonzero polls, since a circle can have zero net displacement; button fields retain their last nonzero sample. Press R to reset before testing another control, or Q to leave. POLLS counts every sampling pass even without movement, so successive reports should show progress. Input-loss samples should stay zero; a nonzero count means dropped events and potentially incomplete totals. This diagnostic does not measure hardware response speed.

### Frames and drawing

`FRAME [count]` waits for 1..60 frame flags, default 1, with input/cancellation
checkpoints. Each frame allows at most 4,096 VERA status polls. Missing status
reports Frame timeout; the count is frames, not milliseconds. It does not
enable CPU interrupts or alter VERA's interrupt-enable register.

| Statement | Contract |
| --- | --- |
| `SCREEN 1` | Own a 320x240, 16-color bitmap, clear it and install the default palette |
| `SCREEN 0` | Restore the text console and release graphics/audio ownership |
| `CLS [color]` | Clear the owned bitmap, default color 0 |
| `COLOR color` | Set the drawing color, initially 15 |
| `PSET x,y[,color]` | Draw one pixel |
| `LINE x1,y1,x2,y2[,color]` | Draw an inclusive integer line |
| `CIRCLE x,y,radius[,color]` | Draw an integer circle, clipped at bitmap edges |
| `TEXT x,y,text[,foreground[,background]]` | Opaque 8x8 glyphs in 40x30 character cells; see below |
| `LOCATE x,y` | Position graphical PRINT at cells 0..39,0..29; see below |
| `PALETTE index,rgb` | Set palette entry 0..15; rgb is 0..4095, packed R*256+G*16+B |

Coordinates and line endpoints must lie within x=0..319, y=0..239. Radius is
0..319; colors are 0..15. Omitted primitive colors use COLOR. Drawing requires
SCREEN 1; invalid arguments report an error before drawing. The bitmap avoids
the console map, font and shell cursor storage.

PRINT supports console and bitmap output. In SCREEN 1 it uses the shared bitmap
font renderer and does not mirror the text to serial. INPUT remains a console
operation: use SCREEN 0 before it; graphical INPUT reports Unsupported. Graphics/audio leases
end on program completion, error, Ctrl-C or return to Ready. Normal cleanup
restores the saved palette/viewport. If saved state cannot be read, recovery
returns to the canonical text console and mutes PSG.

### Bitmap text

`TEXT x,y,text[,foreground[,background]]` requires SCREEN 1 in the same direct
submission or running program. x=0..39 and y=0..29 are character-cell coordinates.
Colors are palette indices 0..15, default foreground 15 and background 0,
independent of COLOR. Each glyph paints both colors using the existing 8x8
font. TEXT leaves the font, palette and console cursor intact.

Text accepts a quoted literal, scalar A$..Z$, or string-array element A$(I).
Assign functions/concatenations first: `A$="SCORE "+STR$(N):TEXT 2,3,A$`.
Inline string expressions are outside this bounded slice. Numeric arguments
accept integer expressions and numeric arrays; inline string-dependent numeric
functions (LEN/ASC/VAL/string comparisons) are not prepared here. Assign their
results to numeric variables first. Syntax/range errors occur before drawing;
text mode reports Unsupported. Errors restore the console as usual.

Values are length counted, including NUL/high bytes, which select font glyphs.
CR returns to column zero; LF starts the next row. Text wraps at column 40,
clips after row 29; use explicit SCROLL to move the bitmap. Rendering checks Ctrl-C per character.
`LOCATE x,y` positions the graphical PRINT cursor at zero-based cells x=0..39,
y=0..29; it requires SCREEN 1. PRINT accepts the same numeric/string expressions,
14-column comma zones, semicolons and newline suppression as console PRINT.
COLOR sets its foreground; the last CLS color supplies its opaque background.
SCREEN 1 initializes white on black and homes the cursor; CLS homes it again.
TEXT has its own explicit cursor/colors and does not move the PRINT cursor.
CR returns to column zero; LF starts the next row. Glyph wrapping and LF each
advance a row. Output clips after row 29 until LOCATE/CLS or SCROLL repositions it. Each character checks Ctrl-C. LOCATE validates
all operands before moving the cursor. See `BASIC BASIC\DEMOS\PRINTGFX.BAS`: wait for
the labels and Q exits; rerunning and pressing Ctrl-C also returns to the shell.

Run `BASIC BASIC\DEMOS\TEXT.BAS`: wait for white/yellow labels on blue, then press Q
to return to the console. Ctrl-C also exits. `GAMES\TEXTDEMO` shows the shared
C renderer; Q, Esc or Ctrl-C returns to the shell. The user reports all supplied hardware smoke steps worked (2026-11-29).

### Explicit bitmap scrolling

SCROLL rows[,color] requires SCREEN 1 in the same submission or running
program. rows is 1..30 text rows (eight pixels each); color is 0..15 and
defaults to the last CLS background. Both accept integer expressions.
The whole bitmap moves upward and exposed pixels receive the fill color.
The graphical PRINT cursor moves upward by that many rows, saturating at row
zero and retaining its column. Output clipping remains the default; SCROLL is
explicit. Hardware sprites stay in place. Invalid arguments give Range/depth
error; missing graphics ownership gives Unsupported. Cancellation can leave a
partially scrolled bitmap, then normal BASIC cleanup restores the text console.
This copies bitmap data; it is not a hardware camera-scrolling API.

### Sprite image and positioning

SPRLOAD "path"[,image] loads exactly 128 raw bytes: a 16x16 image with two
4-bit palette indices per byte, left pixel first. Zero is transparent and
1..15 use the current palette. A quoted literal filename is required. The
optional image ID is a literal 0..3, defaulting to zero. Short/long/missing
files give File error and all handles are closed. Loading hides all four
leased sprite slots; position/enable them again afterward. A failed transfer
may leave partial image bytes but never validates the target image.

SPRITE x,y[,visible[,slot[,image]]] positions one of four logical slots.
x=0..319 and y=0..239 select its top-left; visible is 0/1 (default 1), slot
is 0..3 (default 0), and image is 0..3 (default 0). Integer expressions are
accepted. The selected image must have loaded successfully in this graphics
session, otherwise Unsupported is reported. Out-of-range arguments give
Range/depth error. Multiple slots can select the same image or distinct ones.

Both statements require SCREEN 1 in the same direct submission or running
program. Image data occupies $1D000..$1D1FF. Logical slots map to hardware
0,2,3,4, preserving hardware sprite 1 for the OS cursor. Session completion,
SCREEN 0, error and Ctrl-C hide leased sprites and restore the console/palette.
No RAM bank or catalog slot was added. Sizes, flips, palette banks and larger
resource pools remain deferred. BASIC BASIC/TESTS/GFXCHK.BAS demonstrates explicit
scrolling and four distinct images; see [its scoped hardware check](completed/GRAPHICS_RESOURCES.md).

Run `BASIC BASIC\DEMOS\SPRITES.BAS` for four instances; Q returns to the shell.

Run `BASIC BASIC\DEMOS\SPRITE.BAS` with `GAMES\GAME.SPR` present. Wait for labels
and a white diamond on blue; it moves right in discrete steps and wraps.
Press Q to return to the shell; Ctrl-C also exits. This is an interpreter
smoke test, not a smooth-animation claim. The user confirms these steps work on both physical systems (2026-11-29).

### Sound

`SOUND channel,frequency,volume[,waveform[,route]]` sets raw VERA PSG values.
Channels are 0..15, frequency is 0..32767 raw units, volume is 0..63, and
waveform is 0..255 (default 63). Route is 0=mute, 1=left, 2=right, 3=both
(default). This is not a frequency-in-hertz or music-sequencing interface.
`EFFECT channel,id` starts one shared preset on channel 0..15. IDs are 1=rising
pulse (24 frames), 2=noise hit (12 frames), 3=left/right ping (48 frames).
Both operands are integer expressions. Out-of-range channel/ID reports
Range/depth error; missing/extra operands report Syntax error. There is one active
effect per BASIC session: a new effect replaces the previous one, muting its old
channel. Other channels are untouched. The statement starts immediately and
returns; successful `FRAME` waits advance it once per requested frame. `POLL`,
ordinary statements and time spent loading overlays do not advance it. This is
cooperative sequencing, not IRQ/background playback or wall-clock timing.

Use `EFFECT 0,1:FRAME 24` for a complete pulse. While running a program, alternate
`FRAME 1` with game logic/input. Raw `SOUND` on the effect's channel cancels that
effect before taking over; SOUND on another channel leaves it active. `MUTE`
cancels the effect and stops all PSG channels. SCREEN 0, END/STOP, error, Ctrl-C
and returning to Ready cancel it through existing device cleanup. Completion
clears only the effect's channel. No effect resumes after mute or cancellation.
Preset waveforms/routes are fixed; user-defined sequences and music files are
not exposed by this keyword.

`BASIC BASIC/TESTS/SFXCHK.BAS` exercises all presets, SOUND takeover, mute and the
relocated CIRCLE operation; no input is needed. `BASIC BASIC/TESTS/SFXBRK.BAS` repeats
until Ctrl-C. Native `SFXDEMO.COM` uses the same SDK core/resources directly.
See [the current effect report](../completed/PSG_EFFECTS.md) for deployment and acceptance.

Run `BASIC BASIC\DEMOS\MEDIA.BAS` to draw lines and a circle, play a short tone,
wait for a key and restore text. Ctrl-C also exits. Audible output still
depends on the physical audio path; register checks do not prove it.
PCM, PLAY, further sprite/resource formats and other VERA modes remain
future extensions.

## Planned features

These spellings are targets/proposals, not currently accepted syntax:

| Area | Planned or proposed surface |
| --- | --- |
| Further storage work | Larger/dynamic string storage, random-access channels and broader recovery behavior |
| Further control flow | Multiline IF, structured loops/procedures, continuation semantics |
| Further input | INPUT lists/numeric channels and additional raw-key bindings |
| Values | Real numbers, multidimensional arrays, OPTION BASE, math functions |
| Console/graphics | Richer layout and further modes; explicit SCROLL, bounded TEXT and graphical PRINT/LOCATE are implemented |
| VERA resources and access | BLOAD, further sprite sizes/formats, TILE, VPEEK/VPOKE |
| Sound | PCM, song sequencing/PLAY and user-defined effect resources |
| Board devices | LCD CLEAR/LOCATE/PRINT and additional device queries |
| Files/time/capabilities | Formatted records, SYSINFO$ and richer device information |
| Editing/runtime | Unnumbered structured source, EDIT.COM workflow, error handling, continuation semantics where useful |

Raw PEEK/POKE and INP/OUT semantics have not been chosen; native addresses
cannot have identical device meanings across different CPU maps. Exact names,
argument units, capability behavior and compatibility guarantees for future
features must be specified when implemented. See the
[extension plan](BASIC_PLAN.md#jre8bos-extension-surface).

## Keeping this reference current

The 2026-11-30 memory pass uses a 32-byte VAL conversion window, streaming
longer values through repeated passes. String length remains 255 bytes and
numeric/depth semantics are unchanged. Measurements and hardware checks are in
[INPUT_STACK_PERFORMANCE.md](completed/INPUT_STACK_PERFORMANCE.md).

Every BASIC functionality change must update this reference and the
[feature matrix](BASIC_COMPATIBILITY.md) in the same change. Document spelling,
syntax, direct/program contexts, argument types/ranges/units, side effects,
errors, resource limits and at least one example. Planned syntax must remain
clearly identified until the shipped guest supports it. A parser permissiveness
or an accidental accepted spelling is not automatically a compatibility promise.

Use the existing language fixtures and both guest builds to verify behavior;
add meaningful cases for changed semantics. Hardware extensions reuse shared
app services and must have emulator coverage or a linked item in the
[paused emulator backlog](../../emulator/docs/PAUSED.md). Keep build/run examples,
staged `.BAS` files and this reference aligned as the language grows.

[STREXT.BAS](../../assets/basic/TESTS/STREXT.BAS) demonstrates comparisons, string arrays, binary bytes and MID$ assignment: run BASIC BASIC\TESTS\STREXT.BAS and expect STRINGS COMPLETE. These features retain the 255-byte per-value limit.

The version-10 performance pass reuses inactive source workspace as an engine
snapshot during a command, reducing repeated SD loads. It reserves no extra
banks/catalog slots and changes no language/value/source limits. The snapshot
is invalidated before edits and LOAD can reuse staging; failed LOAD still keeps
the active program. DIM and numeric array writes avoid forwarding overlays.
LED still uses the same shared hardware driver, now bound inside BASICIO.

[String DATA hardware check](completed/STRING_DATA.md): run `BASIC BASIC/TESTS/STRDATA.BAS`; no input is needed.
