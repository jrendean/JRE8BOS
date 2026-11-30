# App-local BASIC overlays

BASIC uses portable C on 65C02 and Z80. The resident OS ABI stays 0x002E;
module format 13 is private to this app; the shared FWRITE and VI modules remain version 12. CPU interrupts remain disconnected.

VI.COM also uses the checked loader and FWRITE.OVL, with a separate kind-8
VI.OVL and fixed editor context. Its code cache and document have their own
bank objects; see [VI.md](VI.md). scripts/app_overlay_build.ps1 supplies shared
build/header/CRC checks for both apps. This remains an app-private format.

## Package and responsibilities

Deploy all eight matching files under OS. Normal make targets stage them.
SAVE protects every basename below, including prefixed paths and mixed case.

| File | Responsibility |
| --- | --- |
| BASIC.COM | Fixed context, character/event queues, cancellation, module loading/restoration and final object release |
| BASIC.OVL | Editing, RUN, NEXT, numeric execution, IF dispatch and source LOAD |
| BASICCTL.OVL | Launch/prompt lifecycle, request scheduling, reporting and deferred SAVE decisions |
| BASICDEV.OVL | Shared retained input, frames, bitmap drawing, sprite positioning, PSG and graphics/audio cleanup |
| BASICIO.OVL | FOR setup/zero-trip scanning, GOSUB/RETURN, INPUT, DATA/READ/RESTORE, LIST, SPRLOAD and LED |
| BASICSTR.OVL | String evaluation, INKEY$, numeric device queries, PRINT and numeric preparation |
| BASICMEM.OVL | DIM, numeric array writes, string commits/MID$, IF branch scanning, graphics TEXT and file-command parsing/protection |
| FWRITE.OVL | FAT replacement from a callback or bank object through fixed workspace |

## Memory and ownership

| CPU range | Use |
| --- | --- |
| $2D00-$3FFF | Fixed frontend/context, event queues and the 96-byte I/O bounce workspace |
| $4000-$41FF | Flat scratch: LOAD sector, string commit/evaluation value, per-expression keyboard cache |
| $4200-$7CFF | One code overlay and its private BSS |
| $7D00-$7EFF | Unchanged minimum 512-byte C stack reserve |

BASICIO's lexical source line and READ target list now share the value scratch
while no string evaluation/commit is live. Their combined size is checked against
256 bytes; targets retain the full accepted count. This recovers 198 bytes of
private BSS on each CPU. BASIC's graphics flag also records whether a successful
SPRLOAD validated its one sprite image; the fixed runtime layout is unchanged.

BASIC-A and BASIC-B each reserve 65,535 bytes. Source still uses only the
first 32 KiB of either object: the maximum remains 32,767 ASCII bytes. Edits
and LOAD swap handles only after success. The original BASIC-A handle remains
valid until exit, even when it becomes staging, so its additional storage can
hold private state and code caches without a fifth catalog slot.

| Offset inside BASIC-A, not a CPU address | Use |
| --- | --- |
| $8000-$8FFF | Device state, retained input and saved graphics session |
| $9000-$9FFF | Validated BASICCTL payload cache |
| $A000-$FFFE | Validated BASICDEV payload cache |

Compile-time/build checks bound device state and both cache slots. Numeric
arrays still allocate two banks lazily; strings allocate four. Peak use is
14 app banks and four catalog slots, versus ten banks before the service
storage. RUN/NEW/successful LOAD release arrays/strings; failed LOAD, edits,
SAVE, END/STOP and runtime errors retain values. Exit releases all objects,
including private storage within both source objects.

The string mailbox contains resolved targets, lengths, MID$ parameters and
256 value bytes. BASICSTR and BASICIO evaluate/edit directly into its value
area. BASICMEM retains a separate buffer for old-value reads and atomic MID$
patching. A per-statement INKEY$ cache occupies the unused scratch tail, so
repeated length/window parsing samples each source occurrence once. LOAD and
pending commits never own scratch simultaneously. Code loads preserve it.

BASIC-B offsets $8000-$BFFF cache BASICSTR and $C000-$FFFE cache BASICMEM.
The inactive source object holds the engine at offset 0 and BASICIO at $4000;
these two caches are invalidated before source edits or LOAD. The original
BASIC-A/B handles retain their private tails across source-handle swaps.
Every code cache has a separate slot, avoiding eviction on string commits.
The fixed frontend dispatches service requests and resumes directly; BASICCTL
handles startup, prompting and final reporting.

Source/value transfers use fixed 96-byte I/O scratch. Z80 code restores also
bounce through it, servicing input between chunks. On 6502, fixed frontend code issues a bulk restore directly
into the overlay: the resident reader safely maps/unmaps through its own
small buffer. Overlay callers still bounce before bank services. Bank-window
write buffers remain prohibited. Text, values, mailbox and queues survive swaps.
On Z80, pending mouse X/Y/wheel totals use six fixed bytes instead of one raw
queue slot per motion packet. They emit signed-byte chunks at POLL; arithmetic
overflow is reported as input loss, and real loss clears pending motion.
Cold Z80 module reads service input every 512 bytes and CRC checks every 256
bytes. The raw queue holds 31 other events; cancellation checkpoints capture up to eight
pending events, and POLL drains at most 32, preserving bounded cancellation.

## Yield, switch and resume

The control overlay returns an operation to fixed code, which performs the
switch only after the old module returned. Engine operations are init, submit,
load and resume; reporting belongs to BASICCTL. Engine, control and device API
tables embed a common cache-store prefix. I/O/string/memory tables embed that prefix before execute(basic*); only the writer uses its separate API.

Requests chain without prematurely resuming execution: string evaluation/input
can request a memory commit; file parsing can request source LOAD. On completion
or error the engine resumes once. Init, submit and resume bind storage callbacks
to the current engine code; other modules bind only the adapters they use.
Fixed console, character, cancellation and query callbacks remain callable
throughout. No callback may return into an overwritten overlay.

SAVE defers the writer switch until parsing returns. The fixed command buffer
holds the filename; FWRITE's object-source adapter reads through 64 bytes of
fixed workspace. Active source bytes are streamed, never private cache bytes.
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

See [BASIC_REFERENCE.md](BASIC_REFERENCE.md#input-timing-graphics-and-audio)
for spellings, ranges and units. POLL dispatches bounded queued events through
app_input_state; STICK/STRIG/MOUSE read a fixed sample. Keyboard characters use
a separate bounded FIFO, and Ctrl-C remains a priority cancellation signal.
Queue overflow becomes the same normalized input-loss status as adapter loss.

BASICDEV persists its state before yielding. Graphics uses the shared session
capture/restore helper; raw PSG is owned explicitly. Completion, error, break
or returning to Ready restores text and mutes owned sound. PRINT/INPUT require
text mode. If saved state cannot be read, the shared canonical-console recovery
restores text geometry and mutes PSG. Loss of both readable module code and its
RAM cache remains a fatal session failure; normal module faults are rejected
before any device mutation.

## Private module format, version 13

The 20-byte header uses explicit little-endian unsigned words.

| Offset | Field |
| --- | --- |
| 0..3 | ASCII J8OV |
| 4 | BASIC role versions 13; shared writer and VI remain 12 |
| 5 | CPU 1=6502, 2=Z80 |
| 6 | Role: 1 engine, 2 writer, 3 I/O, 4 strings, 5 memory, 6 control, 7 devices |
| 7 | Reserved zero |
| 8 | Load base $4200 |
| 10 | Payload bytes |
| 12 | API-table address inside payload |
| 14 | BSS start, at/after payload end |
| 16 | BSS bytes |
| 18 | CRC16 over bytes 0..17 and payload |

The loader checks all identity/range fields, API size/address, exact read/EOF
and CRC before publishing an API pointer. Cached modules additionally match the
frontend's expected layout tuple. Older versions and wrong-CPU modules are
rejected. Format 13 unifies command/execution text, reorders fixed fields and uses 96-byte bank transfers. FWRITE retains its version-12 ABI for VI compatibility; all eight matching BASIC files must be deployed together.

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
Further code-load optimization, graphical PRINT/LOCATE, further sprite/resource formats, PCM/music and
the wider BASIC language roadmap remain tracked in BASIC_PLAN.md.

## Current measured regions (2026-11-29)

| Module | 6502 payload/BSS; end | Z80 payload/BSS; end |
| --- | --- | --- |
| stub | 4208/632; $3FE8 | 3679/638; $3DDD |
| BASIC | 14522/0; $7ABA | 12599/2; $7339 |
| BASICCTL | 2938/0; $4D7A | 1939/2; $4995 |
| BASICDEV | 14449/634; $7CEB | 12596/636; $75B0 |
| BASICIO | 15080/10; $7CF2 | 13686/12; $7782 |
| BASICSTR | 15096/0; $7CF8 | 13382/2; $7648 |
| BASICMEM | 14730/258; $7C8C | 12205/260; $72B1 |
| FWRITE | 14234/559; $7BC9 | 12564/563; $7547 |

The fixed frontend has 24/547 bytes of space on 6502/Z80; further growth requires space
recovery. The builder enforces these boundaries rather than reducing the stack.
