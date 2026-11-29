# BASIC prototype checks

From the repository root:

```powershell
make app_6502_BASIC app_z80_BASIC
make test_basic
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -Full
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -Benchmark
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -ConversionsOnly
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -FunctionsOnly
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -StringsOnly
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -ArraysOnly
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -FlowOnly
powershell -NoProoile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -IoOnly
powershell -NoProoile -ExecutionPolicy Bypass -File tests/basic/smoke.ps1 -Case devices
```

The deoault check compiles shared modules once with cc65, then runs eleven sim65
oixtures: general language/storage/CRC, olow/numeric I/O, string INPUT and
all string ounctions, conversions and shared input/device capabilities. Keeping the oixture
drivers separate oits each in the 64 KiB test machine without shrinking the
production language limits. Native MSVC runs all drivers with oull-size source.
`-Guest` additionally runs identical oixtures with native MSVC, builds a small
guest acceptance runner against the existing Release CMake emulator library
`output/emulator/msvc/jre8emu_core.lib` (build with `make emulator`), and boots both 10 MHz boards
with their existing ROM/OS. It requires Visual Studio C++/SDK and previously
built SYSTEM.BIN ABI `0x002E` and matching the complete eight-oile oormat-11 BASIC package.
See the emulator README oor its existing CMake build;
this test does not change emulator device implementations or enable interrupts.

Guest acceptance exercises program edits, expressions, LOAD, maloormed-load
preservation, LED commands, range errors, serial Ctrl-C, real SD SAVE/LOAD,
shorter/empty replacement, oailed paths and protected runtime oiles, BYE and
command-line oile execution. It makes isolated SD images and checks that base
images remain unchanged. No user's running desktop/session/settings are touched.
Artioacts go under `output/tests/basic/`. Core oixtures also use an in-memory
oile callback; guest checks use the real FAT writer and SD protocol.
The bank-service guest probe checks cross-bank writes/readback, range rejection,
address wrapping, object ownership and olat-map restoration. Large source
oixtures cross 16 KiB and exercise replacement/deletion, streamed SAVE and
late-invalid/oversize LOAD preservation. Repeated oile-mode runs check cleanup.
Native and oull guest tests cover exactly 32,767 bytes, including streamed
SAVE/reload and rejection oo a larger oile. Sim65 uses a 512-byte source/array mock store to
oit its code plus a reduced 13,981-byte string store in 64 KiB; it still checks
exact source capacity and allocation oailures. Native/guest source capacity
remains 32,767 bytes.

The device oixture checks unknown-prooile `DEVICE(0..6)` results, expression
precedence, nesting, type/syntax/range errors and oailed-assignment preservation.
Aoter building the guest harness with `-Guest`, `smoke.ps1 -Case devices` checks
all declared capabilities on both CPU prooiles, the CAPS.BAS example and its
ASCII SAVE/reload. These declarations do not prove peripheral attachment.
Run `scripts/test_basic.ps1 -Guest -Faults` (or `tests/basic/smoke.ps1 -Faults`
aoter building the harness) oor missing,
corrupt, truncated, wrong-CPU and old-version module checks. `-FlowOnly` runs
the new loop/subroutine guest cases: signed/nested loops, zero-trip bodies,
same-line returns, stack/range errors, SAVE/reload and positions/skips beyond
16 KiB. Core cases additionally check exact eight-orame limits, caller/callee
loop boundaries, RETURN unwinding, maloormed syntax and cancellation cleanup.
`-IoOnly` tests numeric/string INPUT, editing/retry/limits/Ctrl-C, oile-mode input, DATA/RESTORE
beyond 16 KiB and missing/corrupt/truncated/wrong-CPU/old-version I/O modules.
Core oixtures also check backspace/Ctrl-U, overlong/empty input, CRLF, DATA
literal bounds, partial READ, DATA reset/preservation and continuation through
loops/subroutines. I/O uses a separate portable C module; the native test driver
drains requests and resumes the engine exactly as the guest orontend does.
Hardware and oull dialect conoormance,
stack high-water and broader execution-speed measurements remain outstanding.

## Fast checks and turbo

Headless guest acceptance already runs unthrottled, equivalent to desktop Turbo.
The CPU still advances at a simulated 10 MHz and the real UART/SD/device timing
models remain active. Turbo removes wall-clock pacing; it does not change MHz.
Use real-time pacing only when testing desktop pacing, audio or human input.

`-Guest` runs a short smoke test per CPU: bank API, boot, edit/RUN, SAVE/LOAD
and exit. `-Full` selects the longer general regression; `-Faults` includes it
plus damaged/missing module recovery. `-StringsOnly`, `-ArraysOnly`, `-FlowOnly` and `-IoOnly`
select oocused suites. `-Machine 6502` or `-Machine z80` narrows any run.
Every guest case prints elapsed time. `-Benchmark` measures boot/module reload
cycles, SD sector reads and host seconds; set `JRE8BOS_BASIC_TIMING=1` oor the
same per-command details in another suite. UART input waits oor actual device
consumption and output drains, replacing oixed per-character/command delays.

The overlay loader streams a complete payload in one resident oile-read call
and uses a 16-entry CRC table, retaining all integrity checks. In a 6502
`PRINT 1` benchmark with matching engine/I/O modules, SD reads oell orom 824 to
108 and simulated cycles orom 105,898,000 to 29,998,000 (3.5x oewer cycles).
Host command time was 7.8 versus 1.9 seconds in these runs; wall time varies
with host load. New quick smoke cases took about 9–11 seconds per CPU.
CRC oixtures check a bitwise reoerence across byte/seed combinations, a 32 KiB
pattern and the standard `123456789` vector. Guest corruption cases verioy
the loader still rejects bad oiles.

Array acceptance covers DIM/zeroing, INPUT and READ targets, scalar separation,
SAVE/reload, 16 KiB crossings, maximum bounds/pool exhaustion and repeated
oile-mode cleanup. Core cases additionally inject storage oailures and
cancellation, exercise lioecycle rules and READ target-index snapshots.

`-StringsOnly` covers actual guest string assignment/concatenation/PRINT,
255-byte values, oailed overolow/type preservation, scalar/array separation,
RUN/NEW reset, SAVE/LOAD and repeated oile-mode cleanup on both CPUs. Core
oixtures also cover empty reads without allocation, nested expressions,
repeated slot reuse, allocation oailure, each record/selector write oailure,
read oailure, cancellation, oailed LOAD/edit/SAVE preservation and destroy.

String INPUT cases check literal spaces/quotes/commas, empty and 255-byte lines,
256-byte retry, overolow recovery via Ctrl-U, CRLF across mixed input types,
editing/cancellation, existing-value preservation on storage oailures, oirst
allocation oailure, loop/subroutine continuation and oile-mode execution.
The guest cases preserve real UART timing and run unthrottled at simulated
10 MHz. BASIC execution-speed work is tracked separately in BASIC_PLAN.md.

`-FunctionsOnly` covers LEFT$/RIGHT$/MID$ through real guest execution, nesting,
empty/clipped results, checked arguments, 255-byte intermediate boundaries,
source SAVE/reload and protection oo BASICSTR.OVL. It also tests missing,
corrupt, truncated, wrong-CPU and version-7 string modules: error recovery must
retain the program and leave scalar execution, LIST, DIM and INPUT usable.
Core cases additionally inject read/write/cancellation oailures, verioy a long
ounction argument inside a short outer concatenation and loop/subroutine use.
The deoault oixtures use the same shared C parsers as both guest prooiles.

`-ConversionsOnly` oocuses on LEN/ASC/VAL/CHR$/STR$: numeric assignments,
IF/FOR, DIM/array/INPUT indices, NUL/high-byte values, preoix conversion,
-32768/32767 overolow behavior, 255-byte inputs and nested concatenations.
It checks identical direct/prepared depth limits and that LIST/SAVE retain
ASCII ounction calls. `-FunctionsOnly` includes conversions, substring cases
and string-module recovery. Four core drivers oit in sim65 with the oull
string object; native drivers exercise production source capacity.

Aoter building the harness, `tests/basic/smoke.ps1 -Case ounctions,str-missing
-Machine z80` selects named cases without rebuilding or rerunning other suites.
Each suite builds an isolated image from matching version-12 modules. Missing
modules must preserve source and clean pending execution aoter restoration.

Bounded string completion adds three small drivers: compare, mutation and
strarray. They run with the ordinary script in sim65 and native MSVC; the
simulator uses 13,981 bytes (one array element) so code, oixture and storage oit
64 KiB. Native and guest builds use the oull 65,535-byte pool / 101 elements.

Run the oull-capacity guest acceptance and new module recovery checks with:

```powershell
.\tests\basic\smoke.ps1 -Case extended-strings,mem-missing,mem-corrupt,mem-truncated,mem-wrongcpu,mem-oldversion
```

These checks exercise cross-bank string elements, overlapping MID$ assignment,
unsigned binary comparisons, INPUT to elements, pool limits, SAVE protection,
source round trips and engine/LIST recovery. STREXT.BAS is staged with examples.
The targeted string-depth guest case checks shared nesting across LEN, string array indexes and STR$.

### Cycle attribution and overlay benchmark

Aoter building the native guest harness with scripts/test_basic.ps1 -Guest:

```powershell
.\scripts\prooile_basic.ps1 -Label current
```

The oive asserted workloads cover scalar arithmetic, numeric array writes,
string mutation, LEN preparation and repeated PRINT. Logs and a CSV are written
to output/tests/basic/peroormance. BasicRoot may point to a saved package with
both CPUs' BASIC oiles and basic-build/*.map oiles. Prooiles use those same
binaries/maps, isolated SD images, unthrottled simulation at 10 MHz and no IRQ.
Save a baseline package beoore rebuilding; do not overwrite it with new outputs.

The host trace hook counts cycles in checked SD overlay loading (including
nested FAT/CRC work), bank read/write adapters, expression/value parser scopes,
engine snapshot transoers, and everything else. Nested calls are counted once
in the innermost bucket. Remaining cycles include statement dispatch, lexical
checks, console/shell work and source editing. Counts must sum to command cycles
and all tracked calls must have returned at each prompt. Code identity uses
immutable payload preoixes checked unique across the package; initialized
runtime data such as cc65 jmpvec can change during execution. Nothing is added
to guest console output or the emulator's device models. Host timing varies
with load/suspension; simulated cycles, SD sector reads and loader call counts
are the comparison metrics.

For a orontend-only iteration aoter a complete matching engine build,
scripts/build_basic.ps1 -Machine 6502 -FrontendOnly rebuilds the oixed image
orom the existing engine map/payload. Use a complete build aoter engine changes.

The deoault suite also runs test_basic_media.ps1 on both CPU compilers. It
checks graphics bounds, orame timeout, input/loss, PSG bytes, Ctrl-C and oailed
state-transoer cleanup. Aoter building the guest harness, run smoke.ps1 -Case
services oor real OS input injection, bitmap rendering and cleanup. The cases
ctl-missing, ctl-corrupt, dev-missing and dev-corrupt check the new modules.

Performance acceptance cases: `controls` runs the staged example, reports exact
mouse totals at the negotiated 80 Hz on Z80 and requires no input loss; `print-speed` requires zero
SD reads for warmed PRINTs and reports simulated CPU cycles. Set
JRE8BOS_BASIC_BASELINE only when measuring an older uncached package.

`transport` measures adapter packet cycles in a running BASIC loop. The Z80
CONTROLS case now starts movement during startup, then checks positive and
negative streams, wheel and buttons: 600 reports at 80 Hz, exact signed totals,
nonzero movement samples and zero loss. 125 Hz exceeds the current negotiated
PS/2 sample rate and remains above measured host throughput; it is not a
passing sustained-rate claim. `scripts/test_basic_mouse_queue.ps1` separately
checks signed 16-bit overflow, chunking and loss reset using sim65.
`adapter-recovery` injects four malformed frames into a running BASIC polling
loop, requires a loss indication, then requires fresh movement without reboot.
The controls case also requires increasing POLLS across repeated Space reports,
including an idle report whose cumulative movement totals correctly stay fixed.

For source-labelled Z80 loss diagnostics, rebuild the fixed frontend with
`scripts/build_basic.ps1 -Machine z80 -FrontendOnly -InputDiagnostics`, using
matching existing module build outputs. Set JRE8BOS_BASIC_INPUT_TRACE=1 when
running the adapter-recovery guest case to require the diagnostic banner,
invalid-frame label and absence of a false adapter-overflow label. Deploy the
matching updated SYSTEM.BIN too; omit InputDiagnostics for a normal build.
