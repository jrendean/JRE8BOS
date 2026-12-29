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

### Current implementation

Both emulators accept question-mark PRINT, IF with a direct GOTO target,
WHILE/WEND, ON branches and numeric SWAP. BASIC accepts longer
integer and string names, percent suffixes, hexadecimal and octal integers,
infix MOD, integer division and console print zones. Numeric DIM accepts one or two bounds. CLEAR releases variables and
arrays, and RUN can take an entry line. The LCD driver supports
CLEAR, LOCATE and PRINT. DATE$ and TIME$ read a single clock snapshot.

Start with `BASIC BASIC\GWDEMO.BAS`. The [guest checks](../../tests/basic/README.md)
cover the example on each emulated CPU. The [language comparison](BASIC_COMPATIBILITY.md)
tracks manual expectations. Full fractional arithmetic, real variables,
higher-dimensional arrays and output channels remain open.

### Space for the next language change

Private format 24 moves the expression parser to BASICNUM ($1000..$25FF).
Including BSS it uses 2,389 bytes on 6502 and 1,964 on Z80. The first 6502
engine link after the move ends at $7878, freeing 1,144 bytes compared with
$7CF0. Preserve the $7D00 overlay ceiling, 512-byte stack reserve, source
capacity, board services and four catalog slots.
The source service now shares the device image slot. Both CPUs passed
four warm runs with no SD reads (scalar, array, string and function).

The [single-precision kernel](../../src/apps/os/basic/basic_real.c) passes
the same bit-exact conversion, arithmetic and limit probes on both CPU simulators.
It uses 32-bit intermediates and a four-byte value. Linking the kernel with the integer operator parser used 4,590 bytes on
6502 and 4,002 on Z80, including BSS. This measurement excludes the new
parser and formatter. Check PRINT 7/2, assignment, comparison, conversions, array
elements, errors and SAVE/LOAD before enabling real values. Preserve checked
16-bit integer paths for % targets and hardware arguments. The two numeric
array layouts are documented under [DIM](BASIC_REFERENCE.md#dim-and-array-references).

### First compatibility checks

1. Use the published manuals for expected results. Retain original interpreter
   transcripts as a separate verification step. The
   [1986 Microsoft reference](https://www.bitsavers.org/pdf/microsoft/gw-basic/410130013-320-R01-0686_Microsoft_GW-BASIC_Interpreter_Users_Reference_1986.pdf)
   describes the 3.2 family. Verify differences against 3.23 before labeling
   a feature equivalent. Compare behavior using original short ASCII programs.
2. Begin with the [source comparison](BASIC_COMPATIBILITY.md#gw-basic-323-source-comparison).
   Record text, spacing, error line, resulting variable values and file bytes
   where applicable. Use identical inputs on 6502 and Z80. Start with
   integer expressions and PRINT before changing value storage or parsing.
3. Use a single GW-BASIC syntax for direct and numbered source. Update
   examples and test cases alongside language changes. Measure both compiled frontends,
   overlays, bank use, stack and execution time before choosing the design.
   Then prioritize names/types, real math, arrays, control flow and file channels
   according to the accepted version's actual semantics.
4. Keep the [board extensions](BASIC_PLAN.md) available
   through shared services. Cover existing VERA graphics, audio and input, then
   exercise LCD geometry and output, and RTC reads with a missing-device case.
   Verify return to text mode and cleanup on errors and Ctrl-C.

Track language, board extensions and PC-specific dependencies separately.
The initial comparison covers source behavior. Tokenized files, PC addresses,
BIOS calls and an import of another interpreter each need their own decision.

## Recommended sequence

Accepted on both systems: [FILES and shared parser recovery](completed/FILE_SERVICES.md).
Accepted on both systems: [command dispatch recovery](completed/COMMAND_DISPATCH.md),
freeing 387/558 engine bytes on 6502/Z80 (2026-12-02). [Read channels](completed/READ_CHANNELS.md) implement two read-only channels; READCHK.BAS passed on both systems (2026-12-02). Writes remain a separate slice.
Earlier guides are not a cumulative validation list.

## Previous milestone priorities (2026-12-02)

Code-space recovery and [math helpers](completed/MATH_HELPERS.md) are accepted
on both systems. [Scrolling and sprite resources](completed/GRAPHICS_RESOURCES.md) are
implemented, emulator-validated and hardware-accepted on both systems (GFXCHK.BAS, 2026-12-02). The selected BASIC feature milestone is complete. RTC,
further formats and broader language features below remain later work. Native
applications use the same shared graphics/media helpers directly. Amplifier and
BASIC normal/error/Ctrl-C/recovery audio checks now pass on both CPUs; remaining
shared sound features follow this graphics batch.

Defer write/append channels, multidimensional arrays and larger language designs
(floating point, multiline IF, CONT, procedures and broader source changes)
unless a concrete demo-game requirement needs them. Existing arrays and read
channels cover the current demo scope. The table below is a longer-term backlog,
not an instruction to implement the deferred items next. Audio hardware output now works on both CPUs; resume remaining sound work after the math/graphics batches.

| Order | Work | Completion boundary |
|---|---|---|
| 1 | Further graphical text | Initial PRINT/LOCATE, wrapping and clipping are implemented in the current batch; explicit SCROLL is implemented and hardware-accepted on both systems; richer formatting/layout is deferred |
| 2 | More sprite/asset bindings | Four image resources and four logical instances are implemented and hardware-accepted on both systems; further sizes/formats and VRAM/palette allocation are deferred |
| 3 | Array extensions | [String DATA/READ](completed/STRING_DATA.md) is implemented and accepted on both systems (2026-12-02); one-dimensional numeric/string arrays already exist. Define multidimensional arrays, OPTION BASE and explicit bounds/capacity/error semantics as separate bounded slices |
| 4 | File/directory APIs | FILES is implemented and hardware-accepted on both systems (2026-12-02). Two read-only channels, LINE INPUT, EOF and handle cleanup are implemented and accepted on both systems; writes need a separate failed-write contract using shared services. Random records are later |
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
