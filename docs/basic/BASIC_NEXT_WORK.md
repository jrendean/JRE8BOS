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

## Recommended sequence

Accepted on both systems: [FILES and shared parser recovery](completed/FILE_SERVICES.md).
Accepted on both systems: [command dispatch recovery](completed/COMMAND_DISPATCH.md),
freeing 387/558 engine bytes on 6502/Z80 (2026-12-02). [Read channels](completed/READ_CHANNELS.md) implement two read-only channels; READCHK.BAS passed on both systems (2026-12-02). Writes remain a separate slice.
Earlier guides are not a cumulative validation list.

## Near-term priority (user direction, 2026-12-02)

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
| 7 | Remaining board bindings | Define LCD geometry/commands, RTC DATE$/TIME$ and richer capability information (seeded random generation is implemented); use shared services and explicit missing-device behavior |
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
