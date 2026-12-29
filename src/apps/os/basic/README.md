# JRE8BOS BASIC prototype

The [parser/module ownership audit](../../../docs/basic/PARSER_CODE_AUDIT.md)
maps the engine, preparation, transactional stores and overlay callback lifetime,
with measured reuse decisions and validation. Language behavior remains defined
by the reference and compatibility profile below.

One C engine and one OS adapter build for both 65C02 and Z80; future ports use
the same language code when their C app runtime exists. The selected integer milestone is hardware-accepted on both systems (2026-12-02); broader language features remain separate work. See [the full language reference](../../../docs/basic/BASIC_REFERENCE.md),
[the current profile](../../../docs/basic/BASIC_COMPATIBILITY.md)
and [delivery plan](../../../docs/basic/BASIC_PLAN.md) for implemented versus planned work.

Build with `make app_6502_BASIC app_z80_BASIC`. Deploy BASIC.COM, BASIC.OVL,
BASICCTL.OVL, BASICDEV.OVL, BASICIO.OVL, BASICSTR.OVL, BASICMEM.OVL, BASICFIL.OVL, BASICEXT.OVL, BASICRTC.OVL, BASICNUM.OVL and FWRITE.OVL
together under `OS`, with SYSTEM.BIN ABI `0x002E` or later; all twelve package
files must match (BASIC private format 28; shared FWRITE format 12). Normal `apps_6502`/`apps_z80`
staging copies the runtime into `OS` and the [program library](../../../../assets/basic/README.md)
into `BASIC/LEARN`, `BASIC/DEMOS` and `BASIC/TESTS` on each SD tree.
Staging automatically refreshes the managed emulator SD image. The PowerShell
launcher also checks for manual staging edits; reopen an existing emulator
session to use a refreshed image.
On the machine:

```text
A:\>BASIC
10 A=1
20 PRINT A
30 A=A+1
40 IF A<=5 THEN 20
RUN
LOAD "BASIC\LEARN\COUNT.BAS"
RUN
SAVE "BASIC\MYPROG.BAS"
NEW
LOAD "BASIC\MYPROG.BAS"
RUN
LED 1,1
BYE
A:\>BASIC BASIC\LEARN\COUNT.BAS
```

The core has no OS addresses, hardware access, native serialized pointers,
malloc or libc numeric formatting. Its host boundary supplies console,
cancellation, ASCII files and LEDs. Guest reads use the OS file ABI; LEDs reuse
the platform driver. SAVE creates/replaces ASCII files through a shared app-local
FAT writer overlay, including empty programs. Source and module caches use two 65,535-byte bank
objects for transactional edits/LOAD; SAVE streams the active object. Variables
and transfer buffers remain in fixed RAM during code switches. Startup needs
eight free app banks and two catalog slots. DIM lazily allocates one extra
32 KiB object (two banks and one slot); exit releases all objects. See
[the overlay contract](../../../docs/sdk/APP_OVERLAYS.md).
Strings lazily reserve another four banks/one slot; peak use is 14 app banks and
four catalog slots. Shared input/frame/bitmap/PSG bindings are implemented;
VI.COM supplies a standalone edit/save/shell/run workflow. Input recovery is
accepted on both physical CPUs; broader language work, stack measurements and
ongoing BASIC performance improvements remain open.
Emulator writes remain volatile: SAVE persists within the current emulator
session; physical hardware writes the actual SD card.

The guest polls Ctrl-C at statement boundaries through the existing shared
OS input-event API, including serial input. The profile is small:
32,767 source bytes, 79-byte numbered lines, case-insensitive numeric and string names and
bounded expression nesting. FOR/NEXT supports captured bounds, signed STEP
and zero-iteration skips; GOSUB/RETURN resumes after a colon or on the next
line. There are eight active loops and eight pending calls. See FLOW.BAS for
an example: `BASIC BASIC\LEARN\FLOW.BAS`. Double precision, higher-dimensional
arrays, richer loops, other devices and broader recovery remain scheduled work.

Numeric INPUT accepts one signed decimal value with optional prompt, retry and
Ctrl-C. DATA/READ/RESTORE scan mixed fields through logical bank
positions. Try `BASIC BASIC\LEARN\INPUT.BAS` and `BASIC BASIC\LEARN\DATA.BAS`.
The engine yields before BASICIO or BASICSTR is loaded, then resumes with text, variables,
loop/call stacks and DATA position intact. Keep all module files on the SD card.

`DIM A(5)` creates six single-precision cells indexed 0..5. Use `DIM A%(5)` for checked integers. Scalar A remains
separate. Arrays work in expressions, assignments, INPUT and READ. Try
`BASIC BASIC\LEARN\ARRAYS.BAS`. RUN/NEW/successful LOAD clear arrays; SAVE writes
only source. DIM uses BASICMEM and LED uses BASICIO; PRINT uses BASICSTR to preserve the
6502 stack/layout gate. Each active overlay rebinds its storage callbacks.
See [test commands and turbo behavior](../../../tests/basic/README.md#fast-checks-and-turbo).

Strings A$..Z$ start empty and support optional LET, literal/variable assignment,
+ concatenation, parentheses and PRINT. Each value/intermediate is limited to
255 bytes; there is no implicit numeric conversion. A$ is separate from A and
A(). Try `BASIC BASIC\LEARN\STRINGS.BAS`. First nonempty assignment reserves four more
banks and one catalog slot. Slot reuse avoids fragmentation; failed assignment
retains the old value. RUN/NEW/successful LOAD/exit clear strings. Source SAVE
excludes live values. PRINT and array/string assignments use BASICSTR; scalar numeric
assignments stay in the engine. String comparisons and arrays are implemented.

String input is `INPUT A$` or `INPUT "NAME";A$`, in direct mode, RUN or file
execution. It keeps the complete line (spaces, commas and quotes included),
accepts an empty answer and supports Backspace/Delete, Ctrl-U and Ctrl-C.
The 255-byte limit is checked without truncation; overlong input retries.
Try `BASIC BASIC\LEARN\INPUTSTR.BAS`. Numeric INPUT is unchanged. The performance
backlog in [BASIC_PLAN.md](../../../docs/basic/BASIC_PLAN.md#basic-execution-speed-todo)
tracks repeated SD overlay loads and statement latency separately.

Substring functions accept full string expressions and integer bounds:
`LEFT$(A$,3)`, `RIGHT$(A$,3)`, `MID$(A$,4,2)` or `MID$(A$,4)` for the tail.
MID$ positions start at 1; zero counts give empty strings, oversized counts
clip, and negative counts/nonpositive MID$ starts give Range/depth error.
Try `BASIC BASIC\LEARN\STRFUNC.BAS`. LEN/ASC/VAL and CHR$/STR$ are also implemented. See [module/overlay design](../../../docs/sdk/APP_OVERLAYS.md) for the
fixed context, bank objects, module contracts, switching and package validation.

LEN and ASC return integer byte counts and character codes. VAL reads a
single-precision decimal prefix, including E notation. STR$ preserves the
fraction and reserves the leading sign column on positive values and zero. CHR$ accepts 0..255 (including NUL),
ASC rejects empty text, and LEN counts bytes. Numeric and string nesting share
the same four-atom budget. Try `BASIC BASIC\TESTS\STRALL.BAS` for the combined demo.

BASICEXT prepares numeric functions in a temporary fixed statement
copy for the engine/I/O parser, preserving original source columns and saved
ASCII text. BASICMEM parses direct LOAD/SAVE; engine code performs LOAD
after restoration. FOR setup uses BASICIO and zero-trip scanning stays in the
engine. LIST remains available from the engine even if BASICSTR is damaged.
See APP_OVERLAYS.md for contracts and recovery rules.

String support also includes unsigned byte comparisons, DIM A$(upper), INPUT
to string elements, and MID$ assignment. Values retain the 255-byte limit; the
shared pool holds 101 array elements. BASICCTL commits results after the
string evaluator returns. See STREXT.BAS and the language reference.
The fixed frontend restores validated module caches through fixed workspace:
6502 restores use resident copies of at most 512 bytes; Z80 uses a dedicated
256-byte restore buffer. Source/value transfers remain 64/96 bytes on
6502/Z80. Edits and LOAD invalidate source-workspace caches; failed restores
fall back to checked SD loading. Bare and LET-prefixed string/MID$ assignments
avoid no-op preparation. String commits run in BASICCTL after evaluation has
unwound; its cache fits the existing gap before the retained-input ring.
No extra bank/catalog slot is consumed. BASICIO owns LED binding through the
shared driver. Run scripts/performance/profile_basic.ps1 for asserted before/after workloads.

Graphical PRINT and LOCATE use the shared 40x30 renderer. PRINT evaluates one
item into its existing mailbox before yielding to BASICCTL, then resumes in
BASICSTR for another item. Console output uses the same formatter. The runtime
adds only its four-byte cursor. SPRITE accepts four logical instances of one
image; BASICMEM and BASICDEV reuse the same checked argument parser. Shared
VERA helpers skip the OS cursor at hardware sprite 1. See the language reference
and the current six-scenario batch guide for exact limits and deployment.
