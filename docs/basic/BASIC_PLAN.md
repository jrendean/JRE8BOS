<!-- Current implementation/acceptance: BASIC_VALIDATION_BATCH.md; future work: BASIC_NEXT_WORK.md. -->
# Portable General-Purpose BASIC Plan

> Current checkpoint, 2026-12-06: the selected integer milestone and latest CRC/prefix-transfer batch are hardware-accepted on both boards. The current development builds use private-format-28 BASIC packages with shared FWRITE 12. [Current acceptance](../WORK_STATUS.md), [performance evidence](completed/TRANSFER_BATCH.md). This plan retains broader proposals and initial-slice history; those are not missing selected-release features.

Current user priorities (2026-12-02): the selected integer milestone is accepted on both systems, including math/random, read channels, scrolling and four sprite resources. Shared timed PSG core, BASIC/native consumers and all four physical checks are accepted on both CPUs (2026-12-03). Append channels, higher-dimensional arrays and larger language designs remain deferred unless a concrete demo requirement needs them; see [the active backlog](BASIC_NEXT_WORK.md).

Current bounded file slice: [FILES and parser recovery](completed/FILE_SERVICES.md).
FILES is implemented and hardware-accepted on both systems (2026-12-02); the [read channels](completed/READ_CHANNELS.md) implements bounded OPEN/CLOSE, LINE INPUT and EOF, accepted on both systems (2026-12-02).

The historical format-14 performance candidate, stack samples and compression
experiment are measured in [MEMORY_REVIEW.md](../completed/performance/MEMORY_REVIEW.md). The user accepts the hardware smoke on both systems (2026-11-29); physical timing comparisons remain open, and older results below are historical.

The finite initial integer release scope and acceptance gates are defined in
[BASIC_RELEASE_CHECKLIST.md](completed/BASIC_RELEASE_CHECKLIST.md); the broader roadmap remains separate.

Status: active language/performance work, reviewed 2026-11-29. Tracked by [NEXT_WORK.md](../NEXT_WORK.md); shared work and layout
are in [SOFTWARE_DELIVERY_PLAN.md](../SOFTWARE_DELIVERY_PLAN.md).

Emulator feature development is [paused](../../emulator/docs/PAUSED.md). The first
shared C integer prototype lives in `src/apps/os/basic/`, builds as `OS/BASIC.COM`
on both current CPUs, and is documented in [BASIC_COMPATIBILITY.md](BASIC_COMPATIBILITY.md).
It is a feasibility candidate, not a frozen language/engine choice. Direct mode,
numbered editing, control flow, ASCII LOAD and LED bindings are the initial slice.
SAVE now uses a shared app-local FAT overlay, resolving the original monolithic
link overflow without growing SYSTEM.BIN. Execution state remains in the
fixed frontend and source stays banked while code is swapped. See [APP_OVERLAYS.md](../sdk/APP_OVERLAYS.md).
Source now supports 32,767 bytes; one-dimensional banked integer arrays are
implemented. Bounded scalar strings now support assignment, concatenation,
PRINT, INPUT and all eight listed scalar string functions. One-dimensional
string arrays, comparisons and MID$ assignment are implemented too. Real
arithmetic remains open. Core input, frame, bitmap and raw PSG bindings are
implemented, including bounded graphics TEXT; graphical PRINT/LOCATE, further sprite/resource formats and higher-level audio are future
slices. VI's initial edit/save/run workflow is accepted. BASIC remains slow;
performance/memory/code-size work continues alongside language development.
Preserve the 512-byte app stack gate, resident layout and public C interfaces.

## Product And Compatibility Contract

The current shipped syntax and behavior are documented in
[BASIC_REFERENCE.md](BASIC_REFERENCE.md). Update that reference, the feature
matrix and relevant examples whenever functionality changes; proposals below
do not establish working syntax until implemented and verified.

Deliver `OS/BASIC.COM`: interactive direct mode, editable programs,
and `BASIC <file.bas>` execution. Use familiar BASIC constructs with documented
JRE8BOS extensions. The same `.BAS` source
must behave alike on 65C02, Z80, and future supported CPU ports, within declared
resource/capability limits.

Target GW-BASIC 3.23 for numbered ASCII source alongside system extensions.
[Scope and verification](BASIC_NEXT_WORK.md#gw-basic-323-target-for-item-6).
Prioritize usefulness, small-machine feasibility, and identical behavior across
CPU ports. Publish a statement/function matrix: supported, partial, planned, or
intentionally unsupported. Track behavior per feature.
Exact historical floating point, tokenized files, and PC-specific behavior are
optional compatibility projects rather than baseline requirements.

QBasic is especially interesting as an editing and structured-programming
influence. Plan toward readable unnumbered source, named procedures/functions,
and structured control flow after the smallest interpreter fits. A compact
numbered-line mode is an initial implementation option, not a permanent language
restriction. Keep ASCII `.BAS` as the exchange format so `EDIT.COM` can create
and edit programs without knowing interpreter-internal tokens.

Use a portable C interpreter as the recommended starting point. Microsoft's
[published GW-BASIC source](https://github.com/microsoft/GW-BASIC) is historical
assembly source; it is useful as a behavioral reference, but using it directly
would not produce the required common C implementation. Any imported code
requires a recorded source revision and its notices. Compare a small existing
C interpreter against a purpose-built engine using actual compiler size and
compatibility measurements before committing.

## Proposed Implementation And Files

```text
src/apps/os/basic/basic.c           transient_main, direct mode, options, lifecycle
src/apps/os/basic/basic_lex.*       Tokenizer and stable internal token definitions
src/apps/os/basic/basic_parse.*     Expressions, precedence, statement dispatch
src/apps/os/basic/basic_exec.*      Program counter, bounded FOR/GOSUB/control stacks
src/apps/os/basic/basic_program.*   Sorted numbered lines, editing, token storage
src/apps/os/basic/basic_value.*     Numeric semantics, arrays, strings, conversion
src/apps/os/basic/basic_store.*     Flat/banked storage through offsets and object APIs
src/apps/os/basic/basic_files.*     ASCII load/save and later channel operations
src/apps/os/basic/basic_devices.*   JRE8BOS extensions and capability/status handling
src/apps/os/basic/basic_host.h      Console/files/storage/device callback boundary
assets/basic/*/                 LEARN, DEMOS and TESTS with their data and sprites
tests/basic/                    Host runner, fixtures, compatibility expectations
docs/basic/BASIC_COMPATIBILITY.md      Proposed language/extension reference and matrix
```

Keep tokenizer, parser, execution, and values independent of hardware, OS vector
addresses, and native pointer layout. Guest callbacks use `app_common.h`,
resource/bank APIs, and existing app-local device drivers; host tests supply
deterministic callbacks. Use bounded expression recursion or an explicit stack,
and report line-numbered syntax/type/range/out-of-memory errors.

Store program lines as length-delimited token records indexed by line number.
Use fixed-width serialized fields and explicit byte order, with integer
handles/offsets instead of pointers inside banked data. Copy bounded token
chunks into flat workspace for execution. Keep hot variables, control stacks,
and a token cache flat initially; put program text, large arrays, and cold
strings in banked objects when justified. Array/string lifetime and bank
allocation are explicit; changing a line must invalidate cached offsets.

The initial flat prototype has been replaced by a bounded banked source store.
ABI `0x002E` adds `mem_bank_object_write`; BASIC uses logical offsets and fixed
96-byte transfer buffers. Active and staging objects reserve 65,535 bytes each for source and code caches, with
32,767 usable source bytes. Edits/LOAD swap stores only after success; SAVE
streams the active object. Do not bypass the ABI using raw mapping, especially
on 6502 where the bank window overlaps app code and the C stack.

- [x] Specify and measure the smallest safe bank-write API, including transfer
  buffers outside the mapped window, error/partial-write behavior, and object
  ownership. If adopted, update `os.h`, both CPU call gates/stubs, ABI version,
  `../ABI.md`, SDK, and memory/size checks together; rebuild both platforms.
- [x] Implement transactional insertion/replacement/deletion and partial-
  allocation failure recovery through the bounded storage interface.
- [x] Bound scalar strings with reusable double slots per variable; no heap
  reclamation is needed for the current 255-byte scalar profile.
- [ ] Design reclamation only if later dynamic storage or larger strings require it; current scalar/array records reuse bounded double slots.

## Memory And Numeric Feasibility Gate

- [x] Compile the integer/string direct-mode interpreter on both compilers,
  including numeric conversion and runtime libraries; code/BSS/region and
  simulated performance measurements are recorded in ../APP_OVERLAYS.md and below.
- [ ] Measure worst-case stack high-water and physical execution time.
- [ ] Define numeric rules before advertising compatibility: 16-bit signed `%`,
  proposed default single precision, optional `!`/`#` suffixes, division/integer division, MOD,
  overflow, comparisons returning -1/0, coercion, rounding, and PRINT formatting.
  Do not let host `int`, `long`, `float`, endianness, or libc choose behavior.
- [ ] Measure a software numeric backend for consistent real-number behavior;
  choose precision and supported types from actual memory/performance results.
  Historical GW numeric representation is not required. Distinguish a minimal
  integer-only prototype from the later real arithmetic needed for trajectories.
- [x] Reserve bounded workspace for strings, variables, arrays, parser stacks,
  file buffers, and token cache. Test allocation failure and recursion limits.
- [ ] Measure a full projected feature slice, not just an empty parser. If code
  exceeds transient space, reduce the first profile or separately implement a
  portable executable-overlay/loader design. App-local overlays now exist for
  the engine and FAT writer; retain their measured per-region gates as features
  grow. Banked data cannot execute code and does not by itself make a larger
  interpreter fit. Do not relocate OS regions or assume resident overlay
  services exist to get around this gate.

## Language Delivery Tasks

1. [ ] Freeze the compatibility matrix and reference fixtures. Cover whitespace,
   case, comments, quoted colons, operator precedence, errors, and line numbers.
2. [x] Implement direct expressions, `PRINT`, optional `LET`, scalar variables,
   `REM`, numbered-line insert/replace/delete, `LIST`, `NEW`, `RUN`, and `END`.
3. [ ] Inline/nested `IF ... THEN ... ELSE` is implemented and tested. INKEY$ is implemented. GOTO, GOSUB/RETURN,
   bounded FOR/NEXT, STOP, integer INPUT and DATA/READ/RESTORE are implemented.
   Define further break and `CONT` semantics;
   invalidate continuation after program edits.
4. [ ] Extend values: integer DIM/subscripts and 255-byte scalar strings with
   assignment/concatenation/PRINT/INPUT, LEN/ASC/VAL, CHR$/STR$ and LEFT$/RIGHT$/MID$
   are implemented, together with comparisons, one-dimensional string arrays and MID$ assignment. Add multidimensional arrays,
   `OPTION BASE` and required math functions.
   Specify implicit declarations, variable-name significance, and string limits.
5. [x] Implement ASCII `LOAD`/`SAVE` using OS read/path services and app-linked
   FAT mutation code. Stage examples automatically. Preserve the current program
   on a failed load and report failed saves. Measure the FAT write code cost.
6. [ ] Extend the documented language profile where useful: structured loops,
   named procedures/functions, optional line numbers, error handling,
   formatted printing, file channels/EOF, and random-access records
   where needed. Current OS random/in-place file writes are deferred; design
   or explicitly defer those semantics instead of promising them for free.
7. [ ] Add device extensions and graphical compatibility mappings, with help,
   examples, argument validation, timeouts, and cleanup.
   Core shared bindings are implemented: DEVICE, INKEY$, POLL, STICK/STRIG/
   MOUSE, FRAME, bitmap drawing/palette and raw PSG SOUND/MUTE. CAPS.BAS,
   CONTROLS.BAS and MEDIA.BAS demonstrate them; hardware acceptance and
   graphical PRINT/LOCATE, further sprite/resource formats and higher-level sound remain separate;
   bounded TEXT and TEXT.BAS share their renderer with the C TEXTDEMO consumer.
8. [ ] Integrate the `EDIT.COM` workflow: edit ASCII source, save, return to the
   shell, then run `BASIC file.bas`. Defer an integrated IDE until editor and
   interpreter memory/lifecycle contracts are proven. A later Edit/Run shortcut
   must save or preserve dirty source and use the supported app-launch contract;
   do not assume two transient apps can coexist in the same memory window.
   The precursor VI.COM now delivers the standalone edit/save/shell/BASIC
   workflow, with both-CPU guest checks and user acceptance of its hardware
   steps and typing responsiveness. EDIT.COM and an integrated IDE remain
   separate deliverables; see [VI.md](../apps/VI.md).

## JRE8BOS Extension Surface

Core capability, input, frame, bitmap and PSG bindings below are implemented.
Other spellings remain proposals. Specify index bases,
ranges, units, error numbers, and missing-device behavior before implementation.
Keep familiar core statements recognizable; document extensions separately.

| Area | Proposed BASIC surface | Implementation direction |
| --- | --- | --- |
| Capabilities | `DEVICE(0..6)` implemented; `SYSINFO$(...)` proposed | Shared app-linked board declarations; richer information/probes remain future work |
| LEDs | `LED index,state` | Existing LED driver/platform adapter; preserve other UART MCR bits |
| LCD | `LCD CLEAR`, `LCD LOCATE x,y`, `LCD PRINT expr` | Implemented with the shared HD44780 driver, 20×4 geometry and bounded busy polling |
| VERA graphics | SCREEN/CLS/COLOR/PSET/LINE/CIRCLE implemented; LOCATE implemented with bounded graphical PRINT | Shared 320x240 bitmap primitives and session cleanup; see language reference |
| VERA assets | PALETTE, bounded SPRLOAD/SPRITE implemented; BLOAD/TILE and multiple images proposed | Shared app-linked upload/graphics code and explicit VRAM allocation |
| VERA low level | `VPEEK(address)`, `VPOKE address,value` | Validated VRAM access independent of CPU MMIO/port addressing |
| Audio | SOUND/MUTE implemented; PLAY/PCM proposed | Checked raw PSG values and cleanup; no PC sound equivalence |
| Input | INKEY$/POLL/STICK/STRIG/MOUSE implemented | Shared retained state, explicit SNES bits and signed mouse/wheel samples |
| Frames | FRAME implemented | Bounded polling with cancellation and explicit timeout |
| Storage/time | `LOAD`, `SAVE`, `FILES`, `DATE$`, `TIME$`, `RANDOMIZE` | FAT paths and app-local RTC access; fixed seed available for repeatable tests |

Expose remaining board features, such as I2C, through a later documented device
extension module if useful; keep invasive diagnostics out of the default API.
Decide whether `PEEK/POKE` and `INP/OUT` address actual machine memory/ports or a
portable logical device space. They cannot both mean native CPU access and
guarantee identical program behavior across CPU maps. Prefer portable device
commands for examples and clearly label any raw-access escape hatch.

Commander X16 BASIC is useful inspiration for graphics extensions, but JRE8BOS
does not inherit its ROM/KERNAL or addresses. Pin the installed VERA revision
before mapping features; see the [VERA reference](https://github.com/X16Community/x16-docs/blob/master/X16%20Reference%20-%2009%20-%20VERA%20Programmer%27s%20Reference.md).

## Shared C Services, BASIC Games, And Editing

Use the same app-linked input, graphics, resource, timing, audio, and cleanup
headers/implementations as C games. BASIC statements are bindings to those
services, with validation and language-level error translation. Do not create
a second VERA driver or a separate controller/mouse mapping for the interpreter.

- [ ] Add an original artillery/trajectory example inspired by the style of
  QBasic's Gorilla game: generated skyline/art, players, aiming/power input,
  projectile motion, collision, turn changes, score, restart, and quit. This is
  an acceptance target for BASIC graphics, real arithmetic, sound, input, and
  responsive cancellation; it does not require running the original source
  unchanged or importing its assets.
- [ ] Verify BASIC and an equivalent small C program reach the same graphics
  and input contracts on both CPUs. Text-mode BASIC can use normal console
  services; graphical programs own VERA and may send serial diagnostics without
  reproducing their graphical screen on the terminal.
- [ ] Reuse editor concepts or modules only behind clean source-buffer/UI
  boundaries. `EDIT.COM` remains a usable standalone text editor, not a required
  resident BASIC IDE.

## Acceptance And Remaining Questions

- [ ] Run the same language fixtures on the host engine and both guest binaries;
  use dialect references only for features intentionally given those semantics.
- [ ] Ship examples for language flow, LED patterns, LCD status, graphics,
  sprites, sound, mouse, and SNES. Avoid native addresses in portable examples.
- [ ] Exercise maximum program size, edits during direct mode, OOM, malformed
  files, missing devices, interrupted execution, and cleanup after errors.
- [ ] Hardware-validate both current CPUs; future ports run the same suite when
  their app runtime exists. A missing peripheral gives a defined error or
  capability result rather than a hang.

Questions: Which features are essential in the first portable language profile?
When should unnumbered source and procedures arrive? What numeric precision,
code size, and program-size budget is acceptable? Should a graphics error restore
text immediately? What editor integration is practical under the transient
memory model? Which raw hardware escape hatches are useful? Defaults: ASCII
interchange, standalone Edit/Save/Run workflow, familiar BASIC syntax, portable
device commands, explicit unsupported-feature errors, and cooperative Ctrl-C at
statement and long-operation checkpoints. No historical dialect is mandatory.

## BASIC execution speed TODO

- [x] Profile simulated cycles, SD sector reads and overlay-load counts on both
  10 MHz CPUs. Separate checked SD loading, expression/value evaluation, bank
  adapters, engine-snapshot transfers and remaining work through the existing
  host trace API; guest output and device models are unchanged.
- [x] Reduce redundant module loads: route DIM/numeric array writes directly,
  skip no-op string preparation and ignore INPUT prompts/destination names in
  numeric preparation. Restore engine code from a validated command-local
  snapshot in inactive source workspace, with SD fallback on transfer failure.
- [x] Publish before/after measurements and retain five checked workloads in
  scripts/performance/profile_basic.ps1, including a machine-readable CSV and raw logs.
- [x] Add checked command-local BASICSTR/BASICIO/BASICMEM and service-module
  caching in the format-12 layout. The four-bank service/cache reservation is
  implemented; see ../APP_OVERLAYS.md for current ownership and offsets.
- [ ] Ongoing BASIC speed/memory/code-size improvements: profile the current
  cached implementation's cold/warm loading, CRC, parsing, transfers and latency,
  then publish bounded before/after changes. The older version-10 measurements
  below are historical baselines, not the current package or a completed
  performance objective. Include stack and physical measurements.
- [ ] Measure on physical hardware and measure worst-case stack high-water.
  Preserve shared C semantics, source/value capacities, CRC/header checks,
  disconnected IRQ, resident/public ABI layout and the 512-byte stack gate.
  Any measured assembly proposal still requires the user's approval first.

### Performance pass measurements, 2026-11-26

Original version-9 packages were snapshotted before editing. The same five
asserted workloads ran against original and version-10 packages in isolated
SD images, unthrottled at simulated 10 MHz. This is emulated time, not measured
hardware wall time. Before optimization, checked SD loading accounted for
approximately 96-99.8% of each workload's cycles; parsing, value-bank transfers
and remaining dispatch/console work were much smaller. The change targets that
measured cost rather than changing arithmetic semantics or emulator pacing.
| CPU | Workload | Before (simulated s) | After (simulated s) | Speedup | SD reads before / after |
| --- | --- | ---: | ---: | ---: | ---: |
| 6502 | scalar | 6.552 | 4.788 | 1.37x | 232 / 110 |
| 6502 | array | 29.337 | 13.832 | 2.12x | 1070 / 350 |
| 6502 | string | 38.332 | 18.592 | 2.06x | 1400 / 542 |
| 6502 | functions | 16.389 | 11.124 | 1.47x | 598 / 290 |
| 6502 | print | 10.097 | 7.117 | 1.42x | 366 / 180 |
| z80 | scalar | 7.225 | 4.555 | 1.59x | 208 / 98 |
| z80 | array | 31.550 | 12.695 | 2.49x | 946 / 298 |
| z80 | string | 41.541 | 18.111 | 2.29x | 1248 / 474 |
| z80 | functions | 17.999 | 10.699 | 1.68x | 538 / 260 |
| z80 | print | 11.116 | 6.846 | 1.62x | 330 / 162 |

Each cycle is charged once: nested bank adapters override expression scopes;
SD loading includes its nested FAT/SD/CRC work; snapshot transfers are separate
from ordinary value/source bank access. Remaining cycles include statement
lexing/dispatch, source editing and console/shell work. The profiler checks
scope balance at prompts and that its exclusive buckets sum to command cycles.
Raw data is in output/tests/basic/performance/{baseline,optimized}.csv and
per-CPU logs. Host wall times can include contention or suspension and are not
used for the speedup ratios. See tests/basic/README.md for reproduction.

Version 10 uses the existing inactive source object for the engine snapshot;
no additional app banks or catalog slots are reserved. Invalidate before every
submit and before source LOAD overwrites/swaps staging. A 192-byte fixed bounce
buffer stays below $4000, with SD fallback and normal BSS reset on restore.
LED binding now belongs to BASICIO, using the same shared driver; that frees
fixed space for the transfer buffer. Full matched packages must be deployed.
## Completed bounded string slice (2026-11-26)

- [x] Retain 255-byte strings (user decision); all eight named functions.
- [x] Unsigned byte comparisons in numeric expression contexts.
- [x] One-dimensional string arrays with checked indexes and INPUT targets.
- [x] Atomic, overlapping-safe MID$ assignment for scalars and elements.
- [x] BASICMEM overlay and shared scratch handoff; initially format 9, now deploy the matching format-14 package.
- [ ] The first execution-speed pass above is complete. Remaining speed work and the real arithmetic required by the trajectory example continue. Inline/nested IF is implemented; String DATA/READ is implemented and hardware-accepted on both systems (2026-12-02); multidimensional arrays remain separate future work.

The STREXT.BAS guest run measured approximately 994 million 6502 cycles and
1,080 million Z80 cycles, with 3,628 / 3,236 SD sector reads respectively
(about 99 / 108 simulated seconds at 10 MHz). This is a baseline for the
speed work, not a speed improvement. Host wall times vary with contention and
host suspension; use guest cycles/SD reads for comparisons.

## Inline conditionals, bitmap text and profiling (2026-11-29)

- [x] Inline/nested IF/THEN/ELSE, nearest-ELSE and physical-line branch scope;
  skipped expressions are not evaluated. BRANCH.BAS documents the behavior.
- [x] Shared opaque 8x8 bitmap text, consumed by BASIC TEXT and C TEXTDEMO.
  Literal/scalar/string-array text, checked colors/cell coordinates, wrapping,
  clipping and cancellation; graphical PRINT/LOCATE remains future work.
- [x] Thirteen portable language fixtures, both-compiler media/renderer checks,
  both-CPU guest conditionals/media/text and unchanged production memory gates.
- [x] User reports all supplied BRANCH.BAS, TEXT.BAS and TEXTDEMO hardware smoke steps worked (2026-11-29).
- [ ] Continue profiling/loading/copy reduction and actual stack high-water
  measurements. Compression versus copying remains unmeasured.

The engine was near its 15,104-byte region limit. Moving lexical zero-trip FOR
scanning and LIST to BASICIO made room for conditional dispatch; branch scanning
and TEXT use BASICMEM. Numeric formatting is shared and decimal parsing uses
checked 16-bit arithmetic. No new assembly, resident ABI, bank reservation or
fixed-context growth. At this milestone PRINT still restored the engine between requests;
the sprite/performance follow-up below batches adjacent PRINT statements.
Source remains 32,767 bytes, strings 255 bytes and the production stack gate 512.
Current payload/BSS bounds are in APP_OVERLAYS.md.

Reproduction: build both packages, then run
`scripts/performance/profile_basic.ps1 -BasicRoot <package-root> -Label <label>`.
The pre-change package is preserved locally under
output/tests/basic/performance/before-if; CSV/logs are in that performance
directory as before-if and after-text. These are exclusive simulated cycle
counts at 10 MHz using unchanged emulator devices, not physical timings.
Each workload starts a fresh program; cold RUN includes first-use module loads.
The final adjacent-PRINT workload is warm and performs no SD reads.

| CPU | Workload | Before Mcycles | After Mcycles | Cycle change | SD reads before/after |
| --- | --- | ---: | ---: | ---: | ---: |
| 6502 | scalar | 46.716 | 47.867 | +2.5% | 114/120 |
| 6502 | array | 53.417 | 59.216 | +10.9% | 102/118 |
| 6502 | string | 41.883 | 44.128 | +5.4% | 52/58 |
| 6502 | functions | 34.693 | 35.992 | +3.7% | 52/58 |
| 6502 | print | 14.129 | 13.729 | -2.8% | 0/0 |
| z80 | scalar | 134.644 | 152.944 | +13.6% | 702/837 |
| z80 | array | 130.146 | 163.845 | +25.9% | 527/753 |
| z80 | string | 96.172 | 112.172 | +16.6% | 298/404 |
| z80 | functions | 83.073 | 97.274 | +17.1% | 298/404 |
| z80 | print | 23.242 | 22.294 | -4.1% | 0/0 |

This is feature delivery with a small warm PRINT improvement, **not an overall
speedup**. Larger service modules increase cold SD work, especially on Z80.
Warm PRINT still spends over 90% of its cycles restoring cached code. Loading
and repeated overlay transfers remain the leading measured targets; avoid
treating parser micro-optimizations or a passing size gate as a responsiveness
fix. Hardware measurements with matching binaries/inputs are still required.

## Bounded sprite resources and performance follow-up (2026-11-29)

SPRLOAD accepts a quoted path to exactly 128 raw 4bpp bytes. SPRITE x,y[,visible]
uses one leased 16x16 sprite and palette bank zero. BASIC and the normal C GAME
sprite load share app_sprite_load_16; existing VERA transport, ownership and
cleanup remain common. Multiple sprites, image sizes, tile/bulk formats and
compression are future work. SPRITE.BAS supplies the interactive smoke example.

- [x] Bounded sprite/resource slice complete: the user confirms all supplied
  sprite, cancellation/restart and GAME smoke steps work on both physical
  systems (2026-11-29).

Consecutive PRINT statements on one physical line now execute within BASICSTR,
with independent input caches and cancellation checkpoints. This removes four
cache transfers from the three-PRINT workload (ten becomes six). Numeric keyword
matching reuses the shared lexer, device-number arguments share one parser path,
range failures share a return path, and unary negation uses checked 16-bit logic.
BASICIO reuses the flat value scratch for its lexical line and READ target list,
recovering 198 bytes of private BSS on each CPU without reducing accepted input
or target counts. Source/strings, peak banks/catalog slots and the 512-byte stack
gate are unchanged. The 6502 fixed frontend now exactly fills its region.

A guest regression also exposed stale Ctrl-C delivery: after cancellation, POLL
could see the same character again and break the next program. The fixed input
frontend now delivers Ctrl-C through its priority cancellation slot once, rather
than also adding it to the ordinary event FIFO. The sprite check breaks a run,
executes POLL, then successfully runs another interactive program.

Before/after profiles use the accepted after-text package and after-sprite CSVs
in output/tests/basic/performance. The before package is also preserved locally
under before-sprite. Reproduce with scripts/performance/profile_basic.ps1 and the desired
BasicRoot/Label. These are simulated cycles at 10 MHz, not hardware timing.

| CPU | Workload | Before Mcycles | After Mcycles | Cycle change | SD reads before/after |
| --- | --- | ---: | ---: | ---: | ---: |
| 6502 | scalar | 47.867 | 49.317 | +3.0% | 120/124 |
| 6502 | array | 59.216 | 60.667 | +2.5% | 118/122 |
| 6502 | string | 44.128 | 45.566 | +3.3% | 58/62 |
| 6502 | functions | 35.992 | 37.410 | +3.9% | 58/62 |
| 6502 | print | 13.729 | 8.302 | -39.5% | 0/0 |
| z80 | scalar | 152.944 | 157.795 | +3.2% | 837/866 |
| z80 | array | 163.845 | 168.596 | +2.9% | 753/782 |
| z80 | string | 112.172 | 116.945 | +4.3% | 404/433 |
| z80 | functions | 97.274 | 102.087 | +4.9% | 404/433 |
| z80 | print | 22.294 | 11.955 | -46.4% | 0/0 |

Warm PRINT improves substantially; the larger I/O module adds cold loading cost.
These results do not establish a general interpreter speedup. Overlay transfer,
SD loading and actual stack/timing measurements remain ongoing work.
