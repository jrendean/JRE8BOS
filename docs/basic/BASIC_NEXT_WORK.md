# BASIC remaining work, excluding PSG/audio

2026-12-06: [loading/transfer batch](completed/TRANSFER_BATCH.md) completes the next bounded performance work. Automatic checks and CACHECHK.BAS on both physical systems pass by user report, 2026-12-06. No additional language features or old manual suites are part of this batch.

2026-12-06: [engine atom fast path](completed/ENGINE_ATOMS.md) implements a bounded scalar optimization. Compiler/native checks and ATOMCHK.BAS on both physical systems pass by user report, 2026-12-06. Do not repeat older release suites. The report records the small memory cost and overlay/loading priorities.

Updated 2026-12-02. Current [six-scenario batch](completed/BASIC_VALIDATION_BATCH.md)
implements initial graphical PRINT/LOCATE and four instances of one sprite image;
hardware acceptance passes on both systems by user report (2026-12-02). This orders remaining work after the current code-space,
string-commit and preparation pass. Existing syntax, limits and acceptance are
in the [reference](BASIC_REFERENCE.md), [compatibility matrix](BASIC_COMPATIBILITY.md)
and [release checklist](completed/BASIC_RELEASE_CHECKLIST.md). The larger [language plan](BASIC_PLAN.md)
contains proposals, not a requirement to implement every feature for release.

## GW-BASIC 3.23 target for item 6

On 2026-12-28 the owner selected **[GW-BASIC 3.23](https://gw-basic.com/Download.html)**
as the language target for numbered ASCII programs. Keep VERA, LCD, RTC,
audio and input available as system extensions across CPU ports. The
[current reference](BASIC_REFERENCE.md) governs existing programs. The
compatibility work begins with a comparison of observable behavior. The
older demo-driven deferrals below describe the integer milestone.

### Runtime 29

The [numbered ASCII profile](BASIC_COMPATIBILITY.md#runtime-29) passed the
[physical checks](#physical-acceptance-for-format-29) on both systems. Item 6
is complete for this profile. Keep the twelve runtime files together when
installing a card. The arithmetic overlay's function table changed in format 29.

Run these commands at the shell and BASIC prompts. Use a writable card and
a disposable LOG.TXT in the current directory.

    BASIC BASIC/TESTS/MATHCHK.BAS
    BASIC
    RANDOMIZE 1
    PRINT RND;RND(0);RND(100)
    OPEN "LOG.TXT" FOR APPEND AS 1
    PRINT #1,"APPEND CHECK COMPLETE"
    CLOSE 1
    BYE
    TYPE LOG.TXT

MATHCHK should show three PASS lines and MATH CHECK COMPLETE. The numbers
should read .703125, .703125 and .3515625. Repeating the OPEN through CLOSE
commands should add one more line. Use the
[reference](BASIC_REFERENCE.md#numeric-functions-and-seeded-random-numbers)
to convert older programs that used RND with an integer bound.

### Physical acceptance for format 29

Both boards passed on 2026-12-29 using runtime `8ffdd3a` and the installed ROMs.
The host tested both root shells at 38,400 baud, 8N1. Each CRC32 matched the
corresponding staged SD file. The 17 checks per card covered the twelve
runtime files, MATHCHK.BAS, READCHK.BAS, READONE.TXT, READTWO.TXT and
GWDEMO.BAS. See the [build identities](#release-checks-for-format-29).

| Check | 6502 (COM3) | Z80 (COM4) |
| --- | --- | --- |
| BASIC/TESTS/MATHCHK.BAS | Three PASS lines, 44.1 s | Three PASS lines, 46.0 s |
| BASIC/TESTS/READCHK.BAS | Both PASS lines, 74.4 s | Both PASS lines, 87.0 s |
| BASIC/LEARN/GWDEMO.BAS | ANNA WINS!, 16.3 s | ANNA WINS!, 16.5 s |
| BASIC/DEMOS/CAPS.BAS | All seven declared | All seven declared |
| DATE$ and TIME$ | Unsupported without the clock, prompt recovered | Returned date and time |

Times include loading and shell return. GWDEMO verified the serial result.
CAPS reports firmware declarations. Neither program observes the LCD over
serial. The earlier 6502 restart during READCHK did not recur in this run.
Its cause remains unknown.

On each CPU, RANDOMIZE 1 yielded .703125, .703125 and .3515625 for RND,
RND(0) and RND(100). STR$ gave the same sequence. Nested RND calls advanced
twice. Division by zero returned to Ready and the next PRINT returned 3.5.

Each card lacked the chosen temporary path before the test. APPEND created
it on channel 1. Reopening on channel 2 added a second line. LINE INPUT and
EOF returned 0 after the first line and -1 after the second. A third append
printed ABORT into the draft and then divided by zero. TYPE still returned
only the two committed lines. Their 38 bytes including CRLF matched the
host CRC32 `DD7E9DFC` on each card. DEL removed the temporary file and DIR
confirmed its absence. Both boards returned to the root shell.

### Release checks for format 29

The shared BASIC suite reported 31 passes. Both emulators passed the
seven source comparisons (`gw-baseline`), direct editing and long names
(`gw-names`), the numbered sample (`gw-demo`), LCD and RTC.
The `math` program exercised sample replay, reseeding and nested calls.
Its measured margins were 188 bytes on the 6502 software stack and 268
bytes in the Z80 reserve. These figures apply only to that case.

On each CPU `gw-output` created and reopened files, preserved an unterminated
record on the second channel, rejected a protected path and an oversized
draft, and retained earlier bytes after a division error. Each test used a
private image. Both CPUs rejected older engine and numeric overlays with
valid checksums.

The 6502 uses bytewise assembly for single-precision conversion, rounding
and ordering to keep BASICNUM below $2600. The Z80 uses C. A separate
simulation checked 4,000 deterministic operand pairs against the C arithmetic,
ordering and conversion routines.

The staged OS files match those used by the final math guests byte for byte. The
twelve files include the matching shared writer. Hashes identify the new
numeric service, the component whose dispatch table changed.

| Target | Total runtime bytes | BASICNUM.OVL SHA-256 |
| --- | ---: | --- |
| 6502 | 147,151 | `67B75BFC5A4BF748C6248690C59E7B28DBB7DDB6E79BEB02E65CE595F7ADD3DF` |
| Z80 | 127,645 | `0C57834AC775D4270F77074FE5FB8D34EA1271FC15EAFC35E91B60546A9D8A61` |

### Implemented source features

Both emulators accept `?` for PRINT, IF with a direct GOTO target,
WHILE/WEND, ON branches and numeric SWAP. BASIC accepts longer
numeric and string names, % and ! suffixes, hexadecimal and octal integers,
infix MOD, integer division and console print zones. Numeric DIM accepts one or two bounds. CLEAR releases variables and
arrays, and RUN can take an entry line. The LCD driver supports
CLEAR, LOCATE and PRINT. DATE$ and TIME$ read a single clock snapshot.

Start with `BASIC BASIC\LEARN\GWDEMO.BAS`. The [guest checks](../../tests/basic/README.md)
cover the example on each emulated CPU. The [language comparison](BASIC_COMPATIBILITY.md)
tracks manual expectations. BASICNUM now evaluates fractional expressions in
single precision. BASICSTR prints up to seven significant digits. The guest
case gw-real covers both operations, rounding at % assignments, comparison,
error preservation and a numbered SAVE/LOAD round trip. The cases gw-cells, gw-fields, gw-steps and gw-convert cover typed array
bounds, INPUT/READ, fractional control flow and conversion across overlays.
The standalone [arithmetic tests](../../tests/basic/real.c) check bit patterns on both CPUs.

Private format 29 keeps the expression parser and scalar storage in BASICNUM
($1000..$25FF). Both builds retain the $7D00 overlay limit, the 512-byte
stack reserve, source capacity, board services and four catalog slots.

### Board checks, private format 28

These records refer to the earlier interpreter. See [format 29](#runtime-29)
for the latest board results.

The [physical confirmation](../WORK_STATUS.md#physical-rom-and-basic-confirmation)
covers both CPU ROMs, the taller console font and BASIC on both systems.
The checks below predate the SD layout change. Use the
[current library paths](../../assets/basic/README.md) for repeat runs.

Both boards (6502 on COM3 and Z80 on COM4) ran the programs now at
`BASIC/TESTS/MATHCHK.BAS`, `BASIC/LEARN/GWDEMO.BAS`, `BASIC/DEMOS/CAPS.BAS`
and `BASIC/TESTS/READCHK.BAS`. The first 6502 READCHK invocation
returned to the boot banner after its opening line. Two later runs on that
board passed with the same card. The cause of the restart is unresolved.
CRC32 matched the staged SYSTEM.BIN, all twelve BASIC runtime files and
all three read-check files on both cards. This check used the installed ROMs
before the JRE8BOS Console font change.

PRINT #2 combined a string variable and literals into one line, then wrote
a second record containing 1.25 and -2 to a temporary file on each card.
After CLOSE, LINE INPUT read back both records and EOF returned -1.
TYPE also displayed both lines. The serial test removed its temporary file.
A nested array expression evaluated successfully. After deliberately exceeding
the expression depth limit, both boards evaluated the next expression normally.

### Compatibility boundary

The numbered ASCII profile uses the [1986 Microsoft reference](https://www.bitsavers.org/pdf/microsoft/gw-basic/410130013-320-R01-0686_Microsoft_GW-BASIC_Interpreter_Users_Reference_1986.pdf).
[Expected results](BASIC_COMPATIBILITY.md#gw-basic-323-source-comparison)
are based on the manuals. Comparing transcripts from an original interpreter
remains a distinct verification task. Tokenized programs, x86 memory and
BIOS calls, identical random sequences and PC graphics are outside this
milestone. The board service commands are part of the supported profile.

## Earlier milestones and optional work

Accepted on both systems: [FILES and shared parser recovery](completed/FILE_SERVICES.md).
Accepted on both systems: [command dispatch recovery](completed/COMMAND_DISPATCH.md),
freeing 387/558 engine bytes on 6502/Z80 (2026-12-02). [Read channels](completed/READ_CHANNELS.md) implement two read-only channels; READCHK.BAS passed on both systems (2026-12-02). The format-28 builds add sequential output with one pending draft.
Earlier guides are not a cumulative validation list.

## Previous milestone priorities (2026-12-02)

Code-space recovery and [math helpers](completed/MATH_HELPERS.md) are accepted
on both systems. [Scrolling and sprite resources](completed/GRAPHICS_RESOURCES.md) are
implemented, emulator-validated and hardware-accepted on both systems (GFXCHK.BAS, 2026-12-02). The selected BASIC feature milestone is complete. RTC,
further formats and broader language features below remain later work. Native
applications use the same shared graphics/media helpers directly. Amplifier and
BASIC normal/error/Ctrl-C/recovery audio checks now pass on both CPUs; remaining
shared sound features follow this graphics batch.

Defer random access, higher-dimensional arrays and larger language designs
(double precision, multiline IF, CONT, procedures and broader source changes)
unless a concrete demo-game requirement needs them. Existing arrays and read
channels cover the current demo scope. The table below is a longer-term backlog,
not an instruction to implement the deferred items next. Audio hardware output now works on both CPUs; resume remaining sound work after the math/graphics batches.

| Order | Work | Completion boundary |
|---|---|---|
| 1 | Further graphical text | Initial PRINT/LOCATE, wrapping and clipping are implemented in the current batch; explicit SCROLL is implemented and hardware-accepted on both systems; richer formatting/layout is deferred |
| 2 | More sprite/asset bindings | Four image resources and four logical instances are implemented and hardware-accepted on both systems; further sizes/formats and VRAM/palette allocation are deferred |
| 3 | Array extensions | [String DATA/READ](completed/STRING_DATA.md) is implemented and accepted on both systems (2026-12-02); one-dimensional numeric/string arrays already exist. Define multidimensional arrays, OPTION BASE and explicit bounds/capacity/error semantics as separate bounded slices |
| 4 | File/directory APIs | FILES is implemented and hardware-accepted on both systems (2026-12-02). Read channels, LINE INPUT, EOF and handle cleanup are implemented and accepted on both systems; sequential output uses the SAVE writer on CLOSE. Random records are later |
| 5 | Numeric/math feasibility | Measure a shared software real-number backend on both compilers before integration; define precision, integer/real conversion, division, overflow, formatting and useful math functions and explicit type/suffix rules (integer MOD is already implemented); then build the trajectory example |
| 6 | Structured execution/source | Separately specify multiline IF, CONT and edit invalidation, structured loops/error handling, longer variable names/types, unnumbered source and procedures; preserve current numbered-source compatibility |
| 7 | Remaining board bindings | LCD statements and RTC reads implemented. Expand capability information (seeded random generation is implemented); use shared services and explicit missing-device behavior |
| 8 | Editing/tooling and compatibility research | Extend the existing VI/edit/save/run workflow through a separately scoped EDIT/IDE; compare pinned/licensed C interpreters and dialect/file compatibility only against explicit requirements |

This is a recommended order, not a commitment to one large implementation.
Raw VERA access/PEEK/POKE/port access, tiles/BLOAD and compressed/resource formats
need explicit portability and ownership contracts before exposing spellings.
Larger strings/dynamic reclamation remain deferred unless a measured use case
changes the current 255-byte contract. String INPUT/mutation, inline/nested IF,
core graphics TEXT, four-image sprites, input and ordinary LOAD/SAVE already exist.

## Release closure and ongoing work

- The selected integer release gates are complete. Reuse accepted unchanged behavior; new features receive only change-specific hardware checks.
- Retain sampled stack gates, then investigate worst-case depth and reproducible
  physical timing without conflating emulator cycles with hardware measurements.
- Continue measured startup/runtime, copy/overlay, input-latency and memory/code
  reductions. Audit duplicated helpers, unnecessary linked functions and data
  lifetimes; preserve source/string capacities, bank/catalog limits and errors.
- Keep the reference, feature matrix, fixtures and examples current for every
  language feature. Add boundary, allocation/I/O failure, cancellation and
  future-CPU coverage where relevant, with minimum change-specific manual checks.
- Compare an equivalent BASIC and native C example for shared graphics/input
  contracts and cleanup; native execution keeps its direct performance path.
- Numeric/dialect promotion needs explicit semantics and conformance fixtures;
  present integer BASIC accurately rather than implying general dialect support.

The system-wide sharing review is in [ROADMAP](../ROADMAP.md#general-cleanup-items).
Native games/apps call shared services directly and incur no BASIC interpreter
cost; see [SDK](../SDK.md#basic-and-native-applications). Host-only measurements
and documentation work require no hardware testing. Audio acceptance is complete. Shared PSG sequencer and BASIC/native integration are hardware-accepted; further sound features are separate proposals.
