# BASIC tests

## SD library paths

The guest harness and Make use [the same staging script](../../scripts/build/stage_basic.ps1).
The [program guide](../../assets/basic/README.md) describes LEARN, DEMOS and
TESTS. The `files` case checks the category listing and interrupts a listing
inside LEARN. The `channels` and `graphics-resources` cases use the text and
sprite fixtures under BASIC/TESTS. The `normal` case loads COUNT from
BASIC/LEARN. Saved copies stay on temporary guest images.

## Numeric primitives

`make test_basic` runs the same four-byte numeric tests on both CPU simulators.
The vectors check exact bit patterns, close cancellation, rounding halfway
to the next value, negative results, underflow, overflow and division by zero.
Source-level behavior has its own emulator expectations below.

## GW-BASIC source comparisons

The 24-series package loads BASICNUM once at startup. Test missing,
truncated, damaged, wrong-board and stale arithmetic images with the
`num-*` fixture cases. Run `gw-integer` and `gw-baseline` for the arithmetic
callback across assignment, PRINT, nested functions and comparisons.

In the 64 KiB cc65 simulator, enable the register declarations as in the
guest and keep the full 1 KiB simulator stack. The shared program pool is 384
bytes in these fixtures. The array guest case fills the numeric pool. The simulator checks matrix
shape, row isolation, signed indexes and declaration errors. The loop fixture rejects
attempts to allocate a string object. The array and editing fixtures cover exact capacity and cancellation. Run `make test_basic`
for this group. The guest release harness runs the cases below on both CPUs.

`-Case gw-demo` launches the staged GWDEMO.BAS and compares its console
message, player name and final score against the emulated character display.

`-Case gw-storage` checks shared numeric array space alongside string storage,
repeated RUN, direct access after RUN, NEW and cleanup with only four slots.

`-Case gw-bases` checks hexadecimal and octal constants, percent suffixes,
invalid literals and indexed numeric SWAP in a guest session.

`-Case gw-names` checks long variables, integer suffixes, comments, ranged LIST, program
source preservation, re-edit, LOAD/SAVE and launching a file from the OS prompt.

`-Case gw-round` checks INT and FIX on both sides of zero, large whole
values, nearest-even CINT, conversion range errors and CSNG in direct and
numbered statements. Use infix MOD in new examples.

`-Case gw-loops` checks CLEAR, RUN from a line, nested skipped loops, re-evaluated string conditions,
computed branches, indexed calls and a targeted RETURN in stored programs.

`-Case rtc` checks DATE$ and TIME$ against emulated clock registers, snapshots,
substring handling, stopped and unpowered clocks, and recovery.

`-Case lcd` checks the emulated HD44780 display memory after string and
integer writes, row and screen wraps, invalid statements and a final clear.

`-Case gw-integer` checks signed division, MOD precedence, numeric preparation,
division errors and protection of BASICEXT from SAVE on each CPU.

`-Case gw-output` writes to a private emulator image, reopens the file and
checks string variables, numeric spacing, print zones, automatic close,
protected runtime files and preservation after a program error. APPEND opens
a new path, retains an unterminated record across reopen and leaves the prior
contents intact after a runtime failure. The fixture includes an oversized
file, a protected OS overlay and channel numbers with and without `#`.

The `math` case runs `BASIC/TESTS/MATHCHK.BAS` on each guest. Check positive,
omitted, zero, nested and negative RND arguments plus string window replays.
The production overlays use single precision. The integer-only simulator checks RANDOMIZE seeds separately.

To run the runtime-29 checks with a current harness from the repo root:

    ./tests/basic/smoke.ps1 -Executable output/tests/basic/basic-guest.exe -Case math,gw-output,gw-baseline,gw-names,gw-demo,lcd,rtc


`-Case gw-print` checks plain BASIC startup, print zones, signed integer spacing,
statement continuation and identical PRINT rules after a cached relaunch.

`-Case gw-source` checks direct and numbered question-mark PRINT, mixed string
output, IF/GOTO with both outcomes and target syntax through the guest shell.

With the active BASIC images and guest harness built, run
`./tests/basic/smoke.ps1 -Case gw-baseline`. Each program in the
[comparison table](../../docs/basic/BASIC_COMPATIBILITY.md#gw-basic-323-source-comparison)
runs alone with line 10 replaced and NEW between cases. This fixture checks the
current numeric output, including the known truncation of 7/2. Keep this
baseline separate from verified reference results.

Hardware-accepted on both systems (2026-12-03): [PSG effects](../../docs/completed/PSG_EFFECTS.md), all four focused commands passed; no further hardware check remains for this batch. Earlier completed BASIC/audio procedures below are historical, not recurring hardware requests.

2026-12-05 [frontend input audit](../../docs/basic/INPUT_CODE_AUDIT.md):
`scripts/test/test_basic.ps1` now includes the production frontend loss-ordering/bank
fault regression on both compilers, plus the existing mouse accumulator fixture.
Locally detected loss must precede fresh retained button states, and a bank read
fault must report loss in the current sample. These fault checks require no
manual queue flooding; CONTROLS.BAS remains the ordinary interactive example.

Hardware-accepted on both systems (2026-12-02): [scrolling and sprite resources](../../docs/basic/completed/GRAPHICS_RESOURCES.md), math and BASIC audio normal/error/Ctrl-C/recovery. No hardware checks remain for this batch; recorded procedures are references only.

Hardware-accepted read channels (both systems, 2026-12-02): [validation and recorded hardware procedure](../../docs/basic/completed/READ_CHANNELS.md). READCHK.BAS passed; no further read-channel hardware testing is pending.

# BASIC prototype checks

The repository-audit integration cases are opt-in: `audit-frontends`,
`audit-bank-load`, `audit-console`, `audit-bank-api`, `audit-bank-raw` and
`brickrun-cache`. They use private SD images and the normal ROM/OS/app binaries.
They cover changed file parsers/root policy, exact-fit BANK EOF, cursor width,
object ownership, full-bank preservation and cached game entry state. Existing
`files`, `gamecfg` and VI's normal guest case cover shared file-service consumers.
Run the cases relevant to a change; this is not a new recurring hardware suite.

Accepted on both systems (2026-12-02): [command dispatch recovery](../../docs/basic/completed/COMMAND_DISPATCH.md).
Update OS/BASIC.COM, OS/BASIC.OVL and BASIC/TESTS/CMDCHK.BAS from the matching CPU's
staged SD folder, then run `BASIC BASIC/TESTS/CMDCHK.BAS`. Expect two PASS lines and
`COMMAND CHECK COMPLETE`. CMDCHK.BAS has passed on both systems; this procedure
is retained for reference, not as a recurring hardware request.

Accepted on both systems (2026-12-02): [FILES and shared parser recovery](../../docs/basic/completed/FILE_SERVICES.md).
Install the matching package and run `BASIC BASIC/TESTS/FILECHK.BAS` on each CPU.
No input is needed. Check GAME.COM and TEXTDEMO.COM in the short listing, two
PASS lines and `FILE CHECK COMPLETE`. This scenario has passed on both systems;
the procedure is retained for reference, not as a recurring hardware request.

Accepted on both systems (2026-12-02): [string DATA/READ](../../docs/basic/completed/STRING_DATA.md).
On each CPU run `BASIC BASIC/TESTS/STRDATA.BAS`; no input is needed. Expect four PASS
lines and `STRING DATA CHECK COMPLETE`. This is the only hardware scenario for
this change, already passed on both systems. The procedures below are
feature-specific references, not recurring hardware requests.

`scripts/test/test_overlay_read.ps1` checks the real loader with both production
compilers: aligned/exact payload requests around 492/512-byte boundaries,
payload/BSS guards, fault rejection, close-on-error and capture checkpoints.
See [overlay-read measurements](../../docs/basic/completed/OVERLAY_READ_PERFORMANCE.md).

## Performance/memory candidate: private format 16

Install all nine matching BASIC files from output/sd/<cpu>/OS together. BASIC's
seven code modules use header version 16; the shared FWRITE remains version 12.
VI files, OS ABI, ROM and ATtiny firmware are unchanged. Old BASIC modules are
rejected even with valid CRCs. Source stays ordinary ASCII with the same limits.

Reproduce the measured work after building the candidate:

```powershell
./scripts/performance/profile_basic.ps1 -IncludeDevice -Label memory-release
$env:JRE8BOS_BASIC_STACK='1'
./tests/basic/smoke.ps1 -Case @('memory-context','device-batch','stack-stress')
Remove-Item Env:JRE8BOS_BASIC_STACK
./scripts/performance/measure_basic_compression.ps1
```

Stack output is read-only sampled evidence, not a worst-case proof; the RLE
experiment measures flat memory only. See [MEMORY_REVIEW.md](../../docs/completed/performance/MEMORY_REVIEW.md)
for results, margins, scope and remaining release gates.

Hardware retest on **each board**, after copying the matching SD package:

1. Enter BASIC and type the following. RUN should print ONE, TWO, THREE in order.

   ```basic
   30 PRINT "THREE"
   10 PRINT "ONE"
   20 PRINT "TWO"
   SAVE "MEMTEST.BAS"
   NEW
   LOAD "MEMTEST.BAS"
   LIST
   RUN
   BYE
   ```

2. At the shell, run `BASIC MEMTEST.BAS` twice. Each run prints the three words
   and returns to the shell, exercising command-buffer reuse and file-mode startup.
3. Run `BASIC BASIC\DEMOS\MEDIA.BAS`. Check the drawing, press a key to exit, then
   repeat and exit with Ctrl-C. Audible PSG remains a separate amplifier test.
4. Run `BASIC BASIC\DEMOS\CONTROLS.BAS`: move/click/scroll; Space reports, R resets
   totals, Q exits. Check that input still works after the preceding Ctrl-C.
5. Run `BASIC BASIC\DEMOS\SPRITE.BAS`: wait for labels/diamond, then Q to exit.
   To check repeated RUN in one session, enter BASIC, LOAD "BASIC\DEMOS\SPRITE.BAS",
   RUN, press Q to return to Ready, RUN again, press Q, then BYE.
   Caches do not survive application exit;
   animation remains a discrete interpreter demonstration.

Report errors, missing input or changed behavior and which CPU showed them.
The user reports these smoke steps work on both physical systems (2026-11-29). The speed figures in MEMORY_REVIEW are emulator cycle counts; hardware timing
confirmation for this candidate is still open.

For the new conditionals/graphics slice, after building the matching packages:

```powershell
./tests/basic/smoke.ps1 -Case @('conditionals','graphics-text','c-text','sprites')
make test_media
```

These guest cases check branch SAVE/LOAD, actual font-derived bitmap bytes,
scalar/array labels, clipping, preserved font/palette, errors and Q/Ctrl-C shell
recovery. Renderer unit tests deliberately stall VERA DATA reads on both compilers.
On hardware run `BASIC BASIC\TESTS\BRANCH.BAS` (no interaction), then
`BASIC BASIC\DEMOS\TEXT.BAS` and `GAMES\TEXTDEMO` (wait for labels, press Q to exit).
For sprites, update the matching BASIC package, BASIC\DEMOS\SPRITE.BAS and GAME.COM;
keep GAMES\GAME.SPR from normal staging. Run `BASIC BASIC\DEMOS\SPRITE.BAS`, wait for
the diamond to move in discrete steps, then press Q. Repeat with Ctrl-C, then
run it again and exit with Q to check cancellation is not replayed. Finally run
`GAMES\GAME` and exit with Q; its ordinary sprite load now uses the same helper.
The sprites guest case checks actual image/attribute bytes, short/long/missing
files, unsupported/range failures, file recovery, Ctrl-C followed by POLL and
the shipped example. The user confirms these smoke steps work on both physical systems (2026-11-29).

From the repository root:

```powershell
make app_6502_BASIC app_z80_BASIC
make test_basic
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest -Full
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest -Benchmark
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest -ConversionsOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest -FunctionsOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest -StringsOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest -ArraysOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest -FlowOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test/test_basic.ps1 -Guest -IoOnly
powershell -NoProfile -ExecutionPolicy Bypass -File tests/basic/smoke.ps1 -Case devices
```

The default check compiles shared modules once with cc65, then runs fourteen sim65
fixtures: general language/storage/CRC, inline/nested IF, separate flow, numeric I/O
and mixed string DATA, string INPUT and
all string functions, conversions and shared input/device capabilities. Keeping the fixture
drivers separate fits each in the 64 KiB test machine without shrinking the
production language limits. Native MSVC runs all drivers with full-size source.
The monolithic sim65 fixtures reserve 1 KiB of software stack; the independent
production stack gate stays 512 bytes.
`-Guest` additionally runs identical fixtures with native MSVC, builds a small
guest acceptance runner against the existing Release CMake emulator library
`output/emulator/msvc/jre8emu_core.lib` (build with `make emulator`), and boots both 10 MHz boards
with their existing ROM/OS. It requires Visual Studio C++/SDK and previously
built SYSTEM.BIN ABI `0x002E` and matching the complete eight-file format-14 BASIC package.
See the emulator README for its existing CMake build;
this test does not change emulator device implementations or enable interrupts.

Guest acceptance exercises program edits, expressions, LOAD, malformed-load
preservation, LED commands, range errors, serial Ctrl-C, real SD SAVE/LOAD,
shorter/empty replacement, failed paths and protected runtime files, BYE and
command-line file execution. It makes isolated SD images and checks that base
images remain unchanged. No user's running desktop/session/settings are touched.
Artifacts go under `output/tests/basic/`. Core fixtures also use an in-memory
file callback; guest checks use the real FAT writer and SD protocol.
The bank-service guest probe checks cross-bank writes/readback, range rejection,
address wrapping, object ownership and flat-map restoration. Large source
fixtures cross 16 KiB and exercise replacement/deletion, streamed SAVE and
late-invalid/oversize LOAD preservation. Repeated file-mode runs check cleanup.
Native and full guest tests cover exactly 32,767 bytes, including streamed
SAVE/reload and rejection of a larger file. Sim65 uses a 512-byte source/array mock store to
fit its code plus a reduced 13,981-byte string store in 64 KiB; it still checks
exact source capacity and allocation failures. Native/guest source capacity
remains 32,767 bytes.

The device fixture checks unknown-profile `DEVICE(0..6)` results, expression
precedence, nesting, type/syntax/range errors and failed-assignment preservation.
After building the guest harness with `-Guest`, `smoke.ps1 -Case devices` checks
all declared capabilities on both CPU profiles, the CAPS.BAS example and its
ASCII SAVE/reload. These declarations do not prove peripheral attachment.
Run `scripts/test/test_basic.ps1 -Guest -Faults` (or `tests/basic/smoke.ps1 -Faults`
after building the harness) for missing,
corrupt, truncated, wrong-CPU and old-version module checks. `-FlowOnly` runs
the new loop/subroutine guest cases: signed/nested loops, zero-trip bodies,
same-line returns, stack/range errors, SAVE/reload and positions/skips beyond
16 KiB. Core cases additionally check exact eight-frame limits, caller/callee
loop boundaries, RETURN unwinding, malformed syntax and cancellation cleanup.
`-IoOnly` tests numeric/string INPUT, editing/retry/limits/Ctrl-C, file-mode input, DATA/RESTORE
beyond 16 KiB and missing/corrupt/truncated/wrong-CPU/old-version I/O modules.
Core fixtures also check backspace/Ctrl-U, overlong/empty input, CRLF, DATA
literal bounds, partial READ, DATA reset/preservation and continuation through
loops/subroutines. I/O uses a separate portable C module; the native test driver
drains requests and resumes the engine exactly as the guest frontend does.
`-Case string-data` also runs STRDATA.BAS, scans string DATA beyond 16 KiB and
checks direct-mode type-error recovery and destination prevalidation. The data
fixture injects string create/read/write failures and cancellation. The core
fixture omits its unused string backing store and asserts that it never allocates
strings; string fixtures retain their existing capacity and failure checks.
Hardware and full dialect conformance,
stack high-water and broader execution-speed measurements remain outstanding.

## Fast checks and turbo

Headless guest acceptance already runs unthrottled, equivalent to desktop Turbo.
The CPU still advances at a simulated 10 MHz and the real UART/SD/device timing
models remain active. Turbo removes wall-clock pacing; it does not change MHz.
Use real-time pacing only when testing desktop pacing, audio or human input.

`-Guest` runs a short smoke test per CPU: bank API, boot, edit/RUN, SAVE/LOAD
and exit. `-Full` selects the longer general regression; `-Faults` includes it
plus damaged/missing module recovery. `-StringsOnly`, `-ArraysOnly`, `-FlowOnly` and `-IoOnly`
select focused suites. `-Machine 6502` or `-Machine z80` narrows any run.
Every guest case prints elapsed time. `-Benchmark` measures boot/module reload
cycles, SD sector reads and host seconds; set `JRE8BOS_BASIC_TIMING=1` for the
same per-command details in another suite. UART input waits for actual device
consumption and output drains, replacing fixed per-character/command delays.

The overlay loader uses a complete bounded payload read on 6502 and 512-byte
reads with input capture on Z80. It uses a 16-entry CRC table, retaining all
integrity checks. Historical loader optimization: in a 6502
`PRINT 1` benchmark with matching engine/I/O modules, SD reads fell from 824 to
108 and simulated cycles from 105,898,000 to 29,998,000 (3.5x fewer cycles).
Host command time was 7.8 versus 1.9 seconds in these runs; wall time varies
with host load. New quick smoke cases took about 9Ã¢â‚¬â€œ11 seconds per CPU.
CRC fixtures check a bitwise reference across byte/seed combinations, a 32 KiB
pattern and the standard `123456789` vector. Guest corruption cases verify
the loader still rejects bad files.

Array acceptance covers DIM/zeroing, INPUT and READ targets, scalar separation,
SAVE/reload, 16 KiB crossings, maximum bounds/pool exhaustion and repeated
file-mode cleanup. Core cases additionally inject storage failures and
cancellation, exercise lifecycle rules and READ target-index snapshots.

`-StringsOnly` covers actual guest string assignment/concatenation/PRINT,
255-byte values, failed overflow/type preservation, scalar/array separation,
RUN/NEW reset, SAVE/LOAD and repeated file-mode cleanup on both CPUs. Core
fixtures also cover empty reads without allocation, nested expressions,
repeated slot reuse, allocation failure, each record/selector write failure,
read failure, cancellation, failed LOAD/edit/SAVE preservation and destroy.

String INPUT cases check literal spaces/quotes/commas, empty and 255-byte lines,
256-byte retry, overflow recovery via Ctrl-U, CRLF across mixed input types,
editing/cancellation, existing-value preservation on storage failures, first
allocation failure, loop/subroutine continuation and file-mode execution.
The guest cases preserve real UART timing and run unthrottled at simulated
10 MHz. BASIC execution-speed work is tracked separately in BASIC_PLAN.md.

`-FunctionsOnly` covers LEFT$/RIGHT$/MID$ through real guest execution, nesting,
empty/clipped results, checked arguments, 255-byte intermediate boundaries,
source SAVE/reload and protection of BASICSTR.OVL. It also tests missing,
corrupt, truncated, wrong-CPU and version-7 string modules: error recovery must
retain the program and leave scalar execution, LIST, DIM and INPUT usable.
Core cases additionally inject read/write/cancellation failures, verify a long
function argument inside a short outer concatenation and loop/subroutine use.
The default fixtures use the same shared C parsers as both guest profiles.

`-ConversionsOnly` focuses on LEN/ASC/VAL/CHR$/STR$: numeric assignments,
IF/FOR, DIM/array/INPUT indices, NUL/high-byte values, prefix conversion,
-32768/32767 overflow behavior, 255-byte inputs and nested concatenations.
It checks identical direct/prepared depth limits and that LIST/SAVE retain
ASCII function calls. `-FunctionsOnly` includes conversions, substring cases
and string-module recovery. Four core drivers fit in sim65 with the full
string object; native drivers exercise production source capacity.

After building the harness, `tests/basic/smoke.ps1 -Case functions,str-missing
-Machine z80` selects named cases without rebuilding or rerunning other suites.
Each suite builds an isolated image from matching version-12 modules. Missing
modules must preserve source and clean pending execution after restoration.

Bounded string completion adds three small drivers: compare, mutation and
strarray. They run with the ordinary script in sim65 and native MSVC; the
simulator uses 13,981 bytes (one array element) so code, fixture and storage fit
64 KiB. Native and guest builds use the full 65,535-byte pool / 101 elements.

Run the full-capacity guest acceptance and new module recovery checks with:

```powershell
.\tests\basic\smoke.ps1 -Case extended-strings,mem-missing,mem-corrupt,mem-truncated,mem-wrongcpu,mem-oldversion
```

These checks exercise cross-bank string elements, overlapping MID$ assignment,
unsigned binary comparisons, INPUT to elements, pool limits, SAVE protection,
source round trips and engine/LIST recovery. STREXT.BAS is staged with examples.
The targeted string-depth guest case checks shared nesting across LEN, string array indexes and STR$.
The `string-input` case also types `changed` followed by Ctrl-C, checks that
the previous value survives, then enters a full 255-byte value. Cancellation
must discard the pending edit rather than prefix that next entry. This exposed
and now guards the frontend's retained-character queue cleanup.
The `string-input` case also types `changed` followed by Ctrl-C, checks that
the previous value survives, then enters a full 255-byte value. Cancellation
must discard the pending edit rather than prefix that next entry. This exposed
and now guards the frontend's retained-character queue cleanup.

### Cycle attribution and overlay benchmark

`smoke.ps1 -SystemRoot <snapshot>` selects a CPU-organized SYSTEM.BIN snapshot
independently of `-BasicRoot`. This allows shared OS changes to be measured with
an unchanged BASIC package. The `transport` case observes complete latch/clock
transactions, requires all 252 high/low phases across four messages to be at
least 1,200 cycles at 10 MHz, and checks other GPIO bits remain unchanged.
This does not model ATtiny ISR timing or replace physical acceptance. See
[the input/stack measurements](../../docs/basic/completed/INPUT_STACK_PERFORMANCE.md).

For a frozen-candidate release sweep after `scripts/test/test_basic.ps1 -Guest`, run
`scripts/test/test_basic_release.ps1` (optional `-Machine 6502` or `-Machine z80`).
It snapshots nine BASIC files, the kernel, GAME and TEXTDEMO; records revision and SHA-256
manifest, and runs 38 functional cases plus all five header/load faults for
each of seven modules on both CPUs. Read-only stack tracing is enabled throughout.
Per-case logs/results and stack observations go under `output/tests/basic/release`;
the candidate hashes must remain unchanged. `-ResumeRoot <evidence-directory>`
reuses a hash-checked snapshot and skips passing cases at the same source revision.
Failures are recorded while remaining cases continue; any failure makes the
runner return failure after collecting evidence. This is simulated acceptance, not
an audible-audio or physical-board result. The harness and current SYSTEM/ROM,
SD fixtures and bank probe must already be built; the snapshot freezes BASIC,
while each smoke log identifies its isolated SD image. The 6502 uses
`controls-steady`, warming polling before the 80 Hz stream; Z80 uses the original
cold-start `controls`. Neither variant weakens the exact-total/no-loss assertions.
Both 6502 variants currently overflow the emulated adapter queue at 80 Hz;
this is a retained failure, not a passing sustained-rate claim for 6502.

After building the native guest harness with scripts/test/test_basic.ps1 -Guest:

```powershell
.\scripts\performance\profile_basic.ps1 -Label current
.\scripts\performance\profile_basic.ps1 -Warm -IncludeDevice -Label warm-current
```

The five asserted workloads cover scalar arithmetic, numeric array writes,
string mutation, LEN preparation and repeated PRINT. Logs and a CSV are written
to output/tests/basic/performance. BasicRoot may point to a saved package with
both CPUs' BASIC files, basic-build/*.map files and resident maps
(6502/sys.map and z80/system.map). `-Warm` adds a second, unchanged RUN for each
of the four language programs and asserts zero SD reads; `-IncludeDevice`
adds cold and warm graphics runs. Profiles use those same
binaries/maps, isolated SD images, unthrottled simulation at 10 MHz and no IRQ.
BasicRoot selects SYSTEM.BIN as well as BASIC, so saved-package comparisons
also exercise the intended resident bank service.
Save a baseline package before rebuilding; do not overwrite it with new outputs.

The host trace hook counts cycles in checked SD overlay loading, bank adapters,
expression/value parser scopes, preparation, engine snapshot transfers, input
capture, resident bank service and everything else. Resident bank service inside
snapshot/restore scopes has its own cache_bank bucket. Input and resident bank
scopes are separated even inside a cold load. Completed mapped RAM accesses
also provide read/write byte counts. Nested calls are counted once
in the innermost bucket. Remaining cycles include statement dispatch, lexical
checks, console/shell work and source editing. Counts must sum to command cycles
and all tracked calls must have returned at each prompt. Code identity uses
immutable payload prefixes checked unique across the package; initialized
runtime data such as cc65 jmpvec can change during execution. Nothing is added
to guest console output or the emulator's device models. Host timing varies
with load/suspension; simulated cycles, SD sector reads and loader call counts
are the comparison metrics.

See [the warm profile](../../docs/basic/completed/BASIC_WARM_PROFILE.md) for results and the
ranked next experiments. This instrumentation does not change guest binaries.

The profiler also writes `<label>-transitions.csv` with completed module
load/restore edges, counts, inclusive cycles and mapped bytes, plus
`<label>-entries.csv` with selected expression/preparation function counts.
Each cached edge is checked against its module payload size; transfer scopes
must fit within command cycles. Transfer cycles overlap the exclusive buckets,
so do not add the two measurements. See
[the transition profile](../../docs/basic/completed/MODULE_TRANSITIONS.md) for findings
and scope limits. Editing/NEW command records are excluded from workload CSVs.

The `array-write` guest case covers engine-side numeric array writes, nested
targets, preparation, failure preservation, trailing syntax, IF/ELSE and Ctrl-C
with 300 retained reports at 80 Hz. It passes on both the accepted baseline and
the optimized candidate. It is included in the frozen release sweep (64 cases
per CPU); see [measurements and hardware steps](../../docs/basic/completed/ARRAY_WRITE.md).

For a frontend-only iteration after a complete matching engine build,
scripts/build/build_basic.ps1 -Machine 6502 -FrontendOnly rebuilds the fixed image
from the existing engine map/payload. Use a complete build after engine changes.

The default suite also runs test_basic_media.ps1 on both CPU compilers. It
exhaustively checks uppercase, letter classification, token boundaries and
whitespace cursor positions for all 256 byte values using the shared helpers.
It also checks direct ELSE boundaries and first-byte keyword matching across
all byte values, including the register-call declarations used by Z80.
See [code-space measurements](../../docs/basic/completed/CODE_SPACE.md). It also
checks graphics bounds, frame timeout, input/loss, PSG bytes, Ctrl-C and failed
state-transfer cleanup. After building the guest harness, run smoke.ps1 -Case
services for real OS input injection, bitmap rendering and cleanup. The cases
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
passing sustained-rate claim. `scripts/test/test_basic_mouse_queue.ps1` separately
checks signed 16-bit overflow, chunking and loss reset using sim65.
`adapter-recovery` injects four malformed frames into a running BASIC polling
loop, requires a loss indication, then requires fresh movement without reboot.
The controls case also requires increasing POLLS across repeated Space reports,
including an idle report whose cumulative movement totals correctly stay fixed.

The original controls/controls-steady cases contain three 200-report bursts,
not one continuous 600-report stream. Both now pass on 6502 with format 14.
`controls-long` adds a continuous 600-report warmed stream before the original
reset/recovery checks; `controls-cold-long` starts it during cold startup.
`controls-sustained` extends the warmed stream to 3000 reports. All require
exact totals and zero loss. `retention-overflow` holds INPUT open while 2050
alternating button events force the bounded queues to overflow. It requires
loss reporting, correct buttons across queue wrap, fresh motion and INPUT
cancellation without reboot. Fresh movement is injected while INPUT owns the
application input path; the Ready console prompt intentionally drains mouse
packets. Adapter traces report queue wait and minimum clock
phase without modifying the device model. The release runner includes these
cases for both CPUs, alongside the original controls and controls-steady cases.

For source-labelled Z80 loss diagnostics, rebuild the fixed frontend with
`scripts/build/build_basic.ps1 -Machine z80 -FrontendOnly -InputDiagnostics`, using
matching existing module build outputs. Set JRE8BOS_BASIC_INPUT_TRACE=1 when
running the adapter-recovery guest case to require the diagnostic banner,
invalid-frame label and absence of a false adapter-overflow label. Use the
current matching SYSTEM.BIN; changing this optional frontend build flag alone
does not require a new system image. Omit InputDiagnostics for a normal build.

## Hardware validation scope

Keep manual checks proportional to the changed behavior. For each patch, state
the minimum commands, expected output and which CPU ports need testing.
Use automated regressions for unchanged behavior; do not carry earlier manual
checklists into every optimization. Label broader hardware regressions optional
unless the change or a specific unresolved risk requires them. Revisit the
matrix as more CPU ports are added, keeping human testing bounded.

The `string-commit` guest case checks LET/MID$ assignments, nested LEN indexes,
warm reruns, failure preservation, trailing syntax, IF/ELSE and signed numeric
comparison boundaries. `profile_basic.ps1 -IncludeStrings` adds a cold/warm
LET string workload (two rows per CPU), with the same result, cycle, cache-byte
and zero-warm-SD assertions. Run the same harness against both snapshots.
The current [string placement report](../../docs/basic/completed/STRING_PLACEMENT.md)
records the per-workload speed/code tradeoffs and minimum hardware checks.

Batch related work until it adds at most six distinct manual scenarios per CPU,
then stop for user validation. Track which changes each scenario covers; do not
carry accepted scenarios into later batches. Automated tests and headless,
isolated-SD emulator runs cover the wider matrix without requiring an open GUI.
Native games/apps share relevant service fixtures and retain direct execution.

The current `graphics-print` and `multi-sprites` cases check real VERA pixels,
formatted values, cursor resets/wrapping/clipping, slot ranges, reserved cursor
ownership and normal/Ctrl-C cleanup. Fresh-label markers ensure a rerun waits
for new rendering. `c-game` and `c-text` exercise direct native consumers; their
binaries are frozen with the release package. The full matrix has 73 cases per
CPU (38 functional and 35 module faults). The [batch guide](../../docs/basic/completed/BASIC_VALIDATION_BATCH.md)
contains the six manual scenarios and final package/measurement evidence.

Prefer self-checking .BAS programs with clear PASS/FAIL messages for hardware
validation. Ask for typed BASIC statements only when specifically testing direct
mode. BATCHCHK.BAS covers string/commit/comparison checks and prompts for one
word to exercise INPUT; PRINTGFX.BAS and SPRITES.BAS provide visual scenarios.
The `batch-script` guest checks both the successful path and the wrong-input
failure message. Resume the frozen sweep to append new example cases instead
of replaying already-passing cases when production binaries are unchanged.

The FILES fixture additionally exercises directory open/read failures, empty
results, graphics rejection, cancellation and close-on-error with the production
body and a mock OS vector table. `-Case files` checks the real OS service and
runs FILECHK.BAS in each emulator.

Engine atom performance checks: `input_kind.c` exercises the production-engine
evaluator under both compilers; native guest case `atom-check` runs the staged
`BASIC/TESTS/ATOMCHK.BAS` without input. The scoped hardware file passed on both systems by user report, 2026-12-06. No repeat check is pending; see
[the measured report](../../docs/basic/completed/ENGINE_ATOMS.md).

Combined loading/transfer follow-up: native `cache-check` runs the new
`BASIC/TESTS/CACHECHK.BAS` twice and verifies cleanup. The module variant of
`frontend_input.c` reuses the actual loader policy with independent overwrite
extents/failure fakes; `crc.inc` is one retained bit-serial oracle shared by
core and standalone CRC checks. See [batch scope](../../docs/basic/completed/TRANSFER_BATCH.md).

The guest cases `gw-real` and `gw-cells` exercise the shipped evaluator. They cover decimal PRINT and SAVE/LOAD, typed arrays, SWAP, rounding and failure preservation. The monolithic integer fixtures continue to cover the shared parser and storage callbacks.
