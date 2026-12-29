# App-local BASIC overlays

BASIC uses portable C on 65C02 and Z80. The resident OS ABI is 0x002F;
module format 29 is private to this app; shared FWRITE remains version 12; VI,
EDIT and ELIB use private version 16. CPU interrupts remain disconnected.

The [file picker](FILE_PICKER.md) has a separate checked auxiliary window at
$1000–$25FF, using retired boot scratch after SYSTEM starts. FPICK and MODPLAY's
immutable PCMGAIN data use this window in successive exclusive phases. They
share it with EDIT's format-16 kind-17 EDIALOG and kind-18 EPROMPT images,
which call the active UI's renderer and reuse the directory model. VI excludes
the GUI loader. The auxiliary limit remains $2600, below resident workspace.
These modules
do not replace the BASIC/editor overlay or add a BASIC dependency. The editor's
private lifecycle/action contract requires its complete matching version-16 package.
The UI API contains cache/store and run callbacks; buffer adoption/closure run
in ELIB through actions, keeping that code out of each UI image.

VI.COM also uses the checked loader and FWRITE.OVL, with a separate kind-8
VI.OVL, shared kind-12 ELIB.OVL and fixed editor context. Its code cache and document have their own
bank objects; see [VI.md](../apps/VI.md). scripts/common/app_overlay_build.ps1 supplies shared
build/header/CRC checks for both apps. This remains an app-private format.

## Package and responsibilities

Deploy all twelve matching files under OS. Normal make targets stage them.
SAVE protects every basename below, including prefixed paths and mixed case.

| File | Responsibility |
| --- | --- |
| BASIC.COM | Fixed context, character/event queues, cancellation, module loading/restoration and final object release |
| BASIC.OVL | Editing, RUN, NEXT, numeric execution, IF dispatch and source LOAD |
| BASICCTL.OVL | Launch/prompt lifecycle, request scheduling, reporting, string commits/MID$ and deferred SAVE decisions |
| BASICDEV.OVL | Shared retained input, frames, bitmap clear/pixel/line, raw PSG/effects and graphics/audio cleanup |
| BASICIO.OVL | FOR setup/zero-trip scanning, GOSUB/RETURN, INPUT, DATA/READ/RESTORE, LIST and LED |
| BASICSTR.OVL | String evaluation, INKEY$, numeric device queries, PRINT and common console/graphics PRINT formatting |
| BASICMEM.OVL | DIM, sprite positioning, LOCATE, IF branch scanning, graphics TEXT and file-command parsing/protection |
| BASICNUM.OVL | Resident single-precision arithmetic, scalar storage, a 149-byte STR$ buffer and comparison parser (kind 21). The active evaluator supplies its own literal, variable, string and device parser. |
| BASICRTC.OVL | Bind variables, keep an execution copy of the source and read an MCP7940N snapshot for DATE$ and TIME$ (kind 20) |
| BASICEXT.OVL | Prepare numeric expressions containing strings or functions (kind 19) |
| BASICFIL.OVL | Checked LCD output, two sequential read channels, CIRCLE, bitmap scrolling and sprite image loading using shared native services |
| FWRITE.OVL | FAT replacement from a callback or bank object through fixed workspace |

## Arithmetic service

At launch BASICCTL calls the fixed frontend loader once to validate role 21.
Each address occupies two bytes. The overlay contains the function table, code and constant data. The pointer lives in the host table across engine initialization.
The arithmetic code calls back into the active image to evaluate a primary.
Nested calls use the same overlay until evaluation returns. On the next entry
the new caller supplies its own callback. BASICNUM uses no cache or bank object. Its ten-entry table is 20 bytes. The final callback parses the optional RND
argument using the active expression parser. String evaluators use the three
offsets of each RND keyword in the 80-byte input sample area to store a flag
and the seed snapshot. INKEY$ occupies distinct positions.
The 6502 arithmetic helpers use cc65 fastcall in basic_real.s. Z80 uses
the C equivalents in basic_real.c. Both run the same conversion, rounding
and ordering vectors.
String preparation uses six-byte tokens for single-precision results and four
bytes for compact signed comparisons. The IF, ELSE and device scans skip the
entire token because a binary operand can contain punctuation and NUL.
The parser uses the same operator implementation in monolithic fixtures.

## Memory and ownership

| CPU range | Use |
| --- | --- |
| $1000-$25FF | BASICNUM plus private BSS for this invocation. Other applications use this window only after BASIC exits. |
| $2D00-$3FFF | Fixed frontend/context, character queue, Z80 event queue and I/O bounce workspace (64 bytes on 6502, 96 on Z80), plus a dedicated 256-byte Z80 restore buffer |
| $4000-$41FF | Flat scratch: LOAD sector, string value/keyboard cache; final 32 bytes reserved for cache work and the 6502 loader header |
| $4200-$7CFF | One code overlay and its private BSS |
| $7D00-$7EFF | Unchanged minimum 512-byte C stack reserve |

BASICIO's lexical source line and READ target list now share the value scratch
while no string evaluation/commit is live. Their combined size is checked against
256 bytes; targets retain the full accepted count. This recovers 198 bytes of
private BSS on each CPU. BASIC's graphics flag also records whether a successful
SPRLOAD validated each of four sprite image resources.

OPEN FOR OUTPUT uses the top 8 KiB of the GW working object only while the
channel is open. DIM checks that boundary. On CLOSE the editor scratch object
receives the exact output prefix, so the frontend invalidates the engine cache
before the copy starts. SAVE sends the active source to the same FWRITE service.
The destination and length stay in the idle print mailbox through service entry.

BASIC-A and BASIC-B each reserve 65,535 bytes. Source still uses only the
first 32 KiB of either object: the maximum remains 32,767 ASCII bytes. Edits
and LOAD swap handles only after success. The original BASIC-A handle remains
valid until exit, even when it becomes staging, so its additional storage can
hold private state and code caches without a fifth catalog slot.

| Offset inside BASIC-A, not a CPU address | Use |
| --- | --- |
| $8000-$83FF | Device state/session (first 768 bytes); two 67-byte text readers at $8300 |
| $8400-$BFFF | Validated BASICDEV or BASICRTC payload cache, up to 15,360 bytes |
| $C000-$DFFF | 6502 event ring: 2048 four-byte slots, 2047 usable |
| $E000-$FFFE | Validated BASICCTL payload cache, up to 8,191 bytes |

Compile-time/build checks bound device state and both cache slots. Numeric
arrays still allocate two banks lazily; strings allocate four. Peak use is
14 app banks and four catalog slots, versus ten banks before the service
storage. RUN/NEW/successful LOAD release arrays/strings; failed LOAD, edits,
SAVE, END/STOP and runtime errors retain values. Exit releases all objects,
including private storage within both source objects.

The string mailbox contains resolved targets, lengths, MID$ parameters and
256 value bytes. BASICSTR and BASICIO evaluate/edit directly into its value
area. BASICMEM no longer reserves an unused 256-byte string buffer; BASICCTL owns old-value reads and atomic MID$ patching. A per-statement INKEY$ cache occupies the unused scratch tail, so
repeated length/window parsing samples each source occurrence once. LOAD and
pending commits never own scratch simultaneously. Code loads preserve it.

BASICRTC and BASICDEV alternate in the 15 KiB device image slot. The
frontend invalidates the image on an owner change. Both preserve device
state below the slot and the input queue above it. BASICRTC processes BASIC
source before submission. The control module submits execution text through
the normal engine entry when binding succeeds. A temporary bank object
holds the execution copy and a separate name directory at offset 32768.
The dictionary ends at 34954. The numeric arena above it borrows that same
object. The shared catalog has four slots. Source, staging, execution
and strings can therefore coexist. The frontend owns both source handles
and releases each once regardless of the last swap state.
The original and execution handles exchange places only after a complete
translation. They exchange back before the next prompt command, so LIST,
SAVE and editing always see the original records.

Clock and source requests can reuse BASICRTC until a sibling evicts it. The string evaluator scans for clock tokens before evaluating
any operand, then resumes from the original cursor after the read. A 19-byte
snapshot at the end of the expression workspace precedes the 32-byte transfer
scratch. Compile-time bounds separate this from the key cache and string data.

BASIC-B offsets $8000-$BFFF cache BASICSTR and $C000-$FFFE cache one of BASICMEM, BASICFIL and BASICEXT. Loading any of these clears all three validity bits before storing the new image.
The inactive source object holds the engine at offset 0 and BASICIO at $4000;
these two caches are invalidated before source edits or LOAD. The original
BASIC-A/B handles retain their private tails across source-handle swaps.
The memory/file pair shares one slot; replacing either invalidates its peer before writing. Other roles retain their separate slots, including string commits.
The fixed frontend dispatches service requests and resumes directly; BASICCTL
handles startup, prompting, string commits and final reporting.

Source/value transfers use fixed I/O scratch (64 bytes on 6502, 96 on Z80).
Z80 code restores bounce through a dedicated 256-byte fixed buffer, servicing
input between chunks. On 6502, fixed frontend code issues restores of at most 512 bytes directly
into the overlay: the resident reader safely maps/unmaps through its own
small buffer. Overlay callers still bounce before bank services. Bank-window
write buffers remain prohibited. Text, values, mailbox and queues survive swaps.
On Z80, pending mouse X/Y/wheel totals use six fixed bytes instead of one raw
queue slot per motion packet. They emit signed-byte chunks at POLL; arithmetic
overflow is reported as input loss, and real loss clears pending motion.
On both CPUs, cold module payloads first finish the header sector with at most
492 bytes, then read at most 512 bytes per aligned request. Each read services
input; CRC checks also service input every 256 bytes. Previously unaligned
payload requests spanned two sectors; see OVERLAY_READ_PERFORMANCE.md.
Exact-length cache writes service input every 64/96 bytes through
a fixed callback immediately before the context's I/O buffer. This callback
captures Ctrl-C but does not consume it. The Z80 raw queue holds 31 other events;
6502 retains 2047 events in its banked ring. Capture checkpoints take at most eight pending events on 6502 and 32 on Z80; POLL drains at most 2048 and captures input on every event
read, so a retained backlog does not starve the adapter. Both queues are bounded: a long
stream before the first POLL can overflow; loss is reported and polling recovers.

The 6502 frontend uses compiler static locals. Its functions are not reentrant:
capture calls only resident input/bank services, never the loader or cache store.
Cache-store working fields occupy the first six of the final 32 flat-scratch bytes; the 6502 loader reuses that first 12-byte region in a separate phase.
The 6502 loader header occupies the final 20, without overlapping cache work.
Compile-time checks bound the string mailbox/keyboard cache below that reservation.
LOAD may use the full sector scratch when cache store is inactive. Source and
string capacities, 14-bank peak and four catalog slots remain unchanged.

## Yield, switch and resume

The control overlay returns an operation to fixed code, which performs the
switch only after the old module returned. Engine operations are init, submit,
load and resume; reporting belongs to BASICCTL. Engine, control and device API
tables embed a common cache-store prefix. I/O/string/memory tables embed that prefix before execute(basic*); only the writer uses its separate API.

Requests chain without prematurely resuming execution: string evaluation/input
can request a control-module commit; file parsing can request source LOAD. On completion
or error the engine resumes once. Init, submit and resume bind storage callbacks
to the current engine code; other modules bind only the adapters they use.
Fixed console, character, cancellation and query callbacks remain callable
throughout. No callback may return into an overwritten overlay.

Numeric array assignments unwind to the engine's guest adapter, which reuses
the numeric target/write helpers and resumes without a BASICMEM swap. It keeps
the memory service's trailing-syntax check and error cleanup. DIM remains in BASICMEM; string commits use BASICCTL after evaluation unwinds. See [measurements and acceptance](../basic/completed/ARRAY_WRITE.md).

SAVE defers the writer switch until parsing returns. The fixed command buffer
holds the filename; FWRITE's object-source adapter reads through 64 bytes of
fixed workspace. A compile-time check keeps BASIC I/O scratch at least 64 bytes. Active source bytes are streamed, never private cache bytes.
LIST lives in BASICIO; a missing or damaged I/O module reports a file error.

## Code caches

The engine snapshot uses the inactive source object's lower region, which is
scratch between edits/LOAD operations. It is invalidated before numbered edits and
before LOAD can overwrite/swap staging. Control/device caches use BASIC-A's
private tail and survive source edits. Warm loads restore payload and clear BSS.
Cold loads validate the module before caching; failed cache transfers fall back
to the checked SD reader. Device operations require a published device cache
before retaining ownership of display/audio.

Shared app_overlay_store runs in the still-loaded module while saving its own
payload, using fixed workspace for OS bank writes. Fixed basic_module_restore
performs restoration so it cannot overwrite its own running instructions.
Cache-valid flags publish only after complete copies. Exact payload, API-entry
and BSS tuples bind cached modules to the matching frontend build.

NEXT stays in the engine. GOSUB/RETURN live in BASICIO; the resume path applies
their jump/flow before following statements. Report/prompt handling lives in
BASICCTL, recovering engine room without reducing source or string limits.
Read-only module-path pointer tables avoid local-static initialization that
would otherwise require extra CRT setup on Z80.

## Device bindings and cleanup

See [BASIC_REFERENCE.md](../basic/BASIC_REFERENCE.md#input-timing-graphics-and-audio)
for spellings, ranges and units. POLL dispatches bounded queued events through
app_input_state; STICK/STRIG/MOUSE read a fixed sample. Keyboard characters use
a separate bounded FIFO, and Ctrl-C remains a priority cancellation signal.
Queue overflow becomes the same normalized input-loss status as adapter loss.

BASICDEV persists its state before yielding. Graphics uses the shared session
capture/restore helper; raw PSG is owned explicitly. Completion, error, break
or returning to Ready restores text and mutes owned sound. INPUT requires text mode; graphical PRINT uses the shared renderer. If saved state cannot be read, the shared canonical-console recovery
restores text geometry and mutes PSG. Loss of both readable module code and its
RAM cache remains a fatal session failure; normal module faults are rejected
before any device mutation.

## Private module format, version 29

The 20-byte header uses explicit little-endian unsigned words.

| Offset | Field |
| --- | --- |
| 0..3 | ASCII J8OV |
| 4 | BASIC role versions 29; shared writer and VI remain 12 |
| 5 | CPU 1=6502, 2=Z80 |
| 6 | Role: 1 engine, 2 writer, 3 I/O, 4 strings, 5 memory, 6 control, 7 devices, 8 VI, 9 sequential files, 19 expression preparation, 20 source and clock, 21 arithmetic |
| 7 | Reserved zero |
| 8 | Load base $4200 for the swappable modules, $1000 for BASICNUM |
| 10 | Payload bytes |
| 12 | API-table address inside payload |
| 14 | BSS start, at/after payload end |
| 16 | BSS bytes |
| 18 | CRC16 over bytes 0..17 and payload |

The loader checks all identity/range fields, API size/address, exact read/EOF
and CRC before publishing an API pointer. Cached modules additionally match the
frontend's expected layout tuple. Older versions and wrong-CPU modules are
rejected. Format 17 establishes the engine mutable-DATA prefix/immutable-suffix layout for bounded prefix restores; the frontend tracks page-rounded overwrite extents through every module and fully invalidates after the unpinned writer. Format 16 added the BASIC random seed; format 16 added two EOF flags and owned read handles to the private context; format 14 added the fixed transfer-capture callback and uses 64/96-byte
source/value and snapshot transfers on 6502/Z80. Z80 restores use a separate
256-byte buffer without changing the format. FWRITE retains its version-12 ABI for VI compatibility; all
eleven matching BASIC files must be deployed together.

## Strings and numeric preparation

Strings remain binary length-prefixed values up to 255 bytes. Scalar selectors
occupy offsets 0..25; scalar double records use 26..13337. Array descriptors
begin at 13338 and data at 13468. Each array element reserves 513 bytes, giving
101 elements total. Writes publish the selector only after the new record is
complete; failed transfers preserve the old value. MID$ snapshots its RHS and
patches an old-value buffer, preserving overlapping assignment behavior.

String functions/comparisons reparse bounded windows with the existing four-
level depth budget. INKEY$ caches each occurrence during these reparses.
LEN/ASC/VAL, DEVICE/STICK/STRIG/MOUSE and comparisons prepare numeric operands
in the current statement copy using four-byte private atoms. Padding preserves
source columns; stored source, LIST and SAVE remain ordinary ASCII. Preparation
runs only when a statement is reached, respecting REM/DATA and skipped loops.

## Build and checks

Build with make app_6502_BASIC app_z80_BASIC. The builder checks each payload,
BSS, cache slot and the unchanged stack gate. test_basic runs separate sim65
fixtures plus the two-compiler device-backend matrix; -Guest adds native
fixtures and real ROM/OS/SD acceptance. The larger fake-peripheral Z80 fixture
uses its own test-only stack location; production limits are unchanged.

Guest cases cover flow/storage, input injection/loss, graphics pixels, PSG
cleanup, Ctrl-C and missing/corrupt modules. Emulator devices/features are
unchanged. Physical acceptance and worst-case stack high-water remain separate.
Further code-load optimization, graphical scrolling/layout, further sprite/resource formats, PCM/music and
the wider BASIC language roadmap remain tracked in BASIC_PLAN.md.

## Historical measured regions (2026-12-02, format 16)

| Module | 6502 payload/BSS; end | Z80 payload/BSS; end |
| --- | --- | --- |
| stub | 4723/56; $3FAB | 4194/415; $3F01 |
| BASIC | 14988/0; $7C8C | 12841/2; $742B |
| BASICCTL | 7122/258; $5ED4 | 5195/260; $574F |
| BASICDEV | 14398/643; $7CC1 | 12536/645; $757D |
| BASICIO | 13598/8; $7726 | 12330/10; $7234 |
| BASICSTR | 15097/0; $7CF9 | 14050/2; $78E4 |
| BASICMEM | 14689/2; $7B63 | 12481/4; $72C5 |
| BASICFIL | 12846/69; $7473 | 10528/71; $6B67 |
| FWRITE | 14234/559; $7BC9 | 12564/563; $7547 |

The fixed frontend has 85/255 bytes of space on 6502/Z80; further growth requires space
recovery. The builder enforces these boundaries rather than reducing the stack.

The combined [parser optimization](../basic/completed/CALL_CONVENTION.md) is hardware-accepted
on both CPUs by user report (2026-12-01). That report describes the accepted baseline. The current string/control
placement candidate is described in [STRING_PLACEMENT](../basic/completed/STRING_PLACEMENT.md).
The combined [six-scenario batch](../basic/completed/BASIC_VALIDATION_BATCH.md) adds graphical
PRINT/LOCATE and four sprite instances. The 6502 string overlay has 7 bytes free;
all region limits remain enforced. BASICCTL owns deferred formatted PRINT items
as well as string commits, and BASICMEM owns checked sprite positioning.

2026-12-03 effect candidate: retained device state appends seven bytes for one sequencer, below the existing 768-byte boundary before channel state. CIRCLE moves to FILE using the same shared bitmap source with per-consumer feature selection. Device code/BSS has 63 bytes remaining on 6502; stack reservations, source capacity, bank allocation and private format stay unchanged. Exact module tuples/CRC bind matching packages; older matching-format files must not be mixed.

## Format 18 and GW output

The control image needs a larger private cache for the optional GW output
formatter. The 8 KiB input ring stays aligned and has the same usable count.
The frontend enforces matching revisions before calling any private code.
The shared file writer keeps its original version. Reinstall the full package.
A PRINT transfer uses length for the unpadded item, start as a numeric flag,
target.selector for the literal separator or newline, and count for another
item. BASICCTL can emit a second span for padding even at a 255-byte payload.
No cursor into an overlay or evaluator frame survives the transfer.

## Engine prefix reuse (introduced in format 17)

Only BASIC opts into this policy. Its compiler/link gates place all initialized
mutable engine DATA in the first 256 bytes (cc65 jump vector), or reject a Z80
engine with initialized DATA until a prefix is defined. Code/RODATA are immutable.
Each intervening module's payload plus BSS raises an overwrite watermark rounded
up to a 256-byte page; returning to a valid cached engine restores that prefix
and always its first page. Unknown writer extents force a full restore. Cache
read failure falls back to the fully checked loader, and failed cache publication
cannot authorize partial reuse. New private versions reject stale format-16 files.
Other SDK overlay users retain their full validated loads and version-12 format.
See [the batch report](../basic/completed/TRANSFER_BATCH.md) for evidence and limits.
