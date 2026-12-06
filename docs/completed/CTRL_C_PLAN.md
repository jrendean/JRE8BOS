# Transient App Ctrl-C Plan

Archived accepted milestones. Historical checklists below preserve the original investigation and optional stress cases; they are not a new hardware test request. Future latency/adverse-I/O work, mid-file cancellation and adoption in new features remain in [the active backlog](../NEXT_WORK.md).

## Goal

Status: first milestone accepted 2026-11-15 after user hardware testing of INPUT,
BENCH and GAME. After memory recovery, COPY/MOVE file-boundary cancellation is
implemented and host-validated on 2026-11-16; the user confirms it on both CPUs.
See [MEMORY_REVIEW.md](performance/MEMORY_REVIEW.md). Additional stress/latency coverage is
follow-up work, not a blocker to closing the first milestone.

Current follow-up complete, 2026-11-28: the user reports the focused examples
working on both CPUs. Serial/PS2 Ctrl-C delivery, TYPE/HEXDUMP and procedural
VERA cancellation, shell/display recovery and a fresh SD-reading launch are
accepted. Exact latency, adverse-I/O stress and future app adoption remain
separate optional follow-ups; no mid-file COPY/MOVE cancellation is claimed.

Make Ctrl-C request a clean cancellation from normal transient applications.
The result should feel familiar to CP/M/DOS users without allowing a partially
written file, selected bank window, or VERA display mode to be abandoned by an
asynchronous resident kill operation.

## Contract

- The input adapter and UART must deliver Ctrl-C as character value `0x03`.
  Verify each path rather than assuming the app event API already merges them.
- Ctrl-C is a request, not an interrupt that forcibly unwinds an app.
- Apps check it at safe checkpoints and branch to their normal cleanup path.
- Cleanup restores any direct VERA mode, hides/reclaims private sprites, closes
  handles, releases all banked objects, and returns from `transient_main`.
- The shell remains responsible for displaying the next prompt. Its own line
  editor may later clear a partially typed command on Ctrl-C.

The first helper is app-linked, not a resident ABI vector:

```c
unsigned char app_control_event_is_abort(const os_input_event_t* event);
unsigned char app_control_poll_abort(void);
unsigned char app_control_aborted(void);
```

`app_control_event_is_abort()` lets interactive apps such as `EDIT.COM` and
games inspect an event they already polled. `app_control_poll_abort()` is for a
busy, noninteractive command such as a copy or upload loop; it polls one queued
event and returns nonzero only for Ctrl-C. Such commands may discard unrelated
keystrokes while busy, which matches their current no-input behavior.

Busy-loop polling latches the first consumed Ctrl-C. `app_control_aborted()`
reads that latch without polling, and repeated polls after cancellation consume
no more input. Both transient runtimes clear app BSS on launch, so the next app
starts with a clear latch. The event predicate is pure: interactive apps branch
directly to cleanup and do not set the busy-loop latch.

Do not make the OS asynchronously terminate an app. The resident system cannot
know whether the app has mapped graphics state, owns banked data, or is midway
through a filesystem mutation. A cooperative contract is portable to 6502, Z80,
and future CPU targets. The helpers are app-linked; any input-delivery correction
inside the OS must be measured separately for resident size and ABI impact.

## Input Delivery Prerequisite

The original `0x002C` ABI polled adapter messages only. ABI `0x002D` routes
`input_poll` through `sys_input_poll_event()`, sharing console UART decoding and
read-ahead while returning raw adapter events. Alternating source preference
prevents continuous traffic from starving the other source. Serial and adapter
characters share device `0`; supported CSI arrows use the same navigation
messages. No polling event echoes to the console.

- [x] Define one OS-owned nonblocking route for app-visible serial characters
  and adapter events, with fair polling and clear queue ownership. Prefer a
  compatible correction to existing semantics if safe; document any ABI change.
  Do not add direct UART register access to normal apps.
- [x] Focused UART/ATtiny Ctrl-C delivery and busy-app/shell return checks
  accepted on both CPUs, 2026-11-28. Buffered-input/flood/stall permutations
  remain in the optional extended coverage below.
- [x] Interactive loops inspect their already-polled events; abort helpers must
  not steal mouse/key/controller events from another consumer. Define whether
  cancellation remains latched until handled and clear it at app boundaries.
- [x] Bound cancellation checks by checkpoint spacing and I/O-unit duration in
  implemented apps; elapsed latency still needs hardware measurement.
  Checkpoints must not interrupt a mapper transfer or leave FAT metadata halfway
  through its required update. Publish partial-file outcomes; no rollback claim.

## Rollout

Implemented first slice:

| Consumer | Checkpoint | Cancellation result |
| --- | --- | --- |
| `INPUT abort/api/watch/chars/snes/mouse` | Already-polled events, before filtering | Recognize either keyboard source and return; single raw read and line-state diagnostics remain hardware operations |
| `GAMES/GAME` | Event loop and each at-most-512-byte read/upload | Close file, hide game sprite, restore snapshot and explicit text geometry/soft-white palette, clear screen; no banks allocated |
| `app_resource_load_file` | Before each at-most-4-KiB read | Close handle, free this load's banks, return `APP_RESOURCE_ABORTED`, leave output ID unchanged |
| `app_vera_upload_object` | Before each at-most-256-byte upload | Return false, latch abort, retain caller-owned resource; caller restores display/releases resource |
| Allocated `BANK LOAD` | Before each at-most-4-KiB read | Close handle, free unregistered banks; no partial catalog object |
| Raw-bank `BANK LOAD` | Before each at-most-4-KiB read | Close handle; partial raw bytes remain, reported explicitly |
| `VERA load/resource upload` | Between file/read or 256-byte resource chunks | Close file where applicable; retain existing catalog object and partial VRAM bytes, reported explicitly |
| `BENCH block/file/dir/math` | Each sector/read/entry; every 256 math iterations | Close active handle/directory, stop marker, report abort and exit nonzero |
| `COPY` / `MOVE` | Before dispatch, while scanning wildcard entries, before each selected file, and after the command completes | Finish the current file operation; close enumeration; print `COPY: aborted` / `MOVE: aborted` once and exit nonzero. Completed files remain; unstarted files are untouched |

The game saves/restores VERA's display registers and palette on normal exit and
abort because even partial palette uploads change console colors. This is not yet the general
graphics-session library proposed for future apps.

Demo 3 streams assets directly through a flat buffer with progress output. It
no longer exercises the banked-resource loader; its 6502 hardware stall remains
a separate investigation. Explicit text recovery follows the working VERA
RESTORE sequence; palette entry 15 matches boot soft white `$BBB`.

The original COPY/MOVE polling prototype left only 382 bytes of COPY reserve
and was removed. Following FAT memory recovery, the file-boundary implementation
leaves 1,601/1,567 bytes for 6502 COPY/MOVE; the required guard remains 512.
It adds no resident code or ABI change and does not poll inside FAT operations.

Ctrl-C queued during a file waits until that operation returns. `/Y` destination
deletion and its retry form one unit. MOVE also completes source deletion before
checking cancellation. A single-file command can therefore finish its file and
then report cancellation. Completed copies/moves remain committed; unfinished
batches do not roll back earlier files. Existing I/O-error cleanup semantics remain.
No cancellation latency is guaranteed while a file/I/O operation is blocked.

Wildcard batches now use their already-resolved destination paths directly. The
old per-file directory probe invalidated the resident source iterator and could
stop a batch after its first file. Normal single-file destination-directory
resolution is retained. Regression fakes model cursor invalidation on every open,
including an unsuccessful open.

Remaining rollout and design guidance:

1. [x] Accept the first implementation after user hardware validation; retain
   the extended coverage below for future regression/stress runs.
2. [x] Add checkpoints to TYPE file/object output (64 bytes), HEXDUMP output
   (128 bytes), procedural bitmap rows, tile-map rows/scroll steps and sprite
   bounce steps. Output apps close their file before reporting abort. Graphics
   diagnostics hide sprite 0, restore shell text scale/geometry and clear before
   reporting abort. Raw diagnostic writes retain their documented partial bytes.
   Tests exercise interruption/error cleanup in production entry points; focused
   physical checks are now accepted on both CPUs. Stress/latency checks remain
   optional follow-up work.
3. [x] Hardware-check COPY/MOVE file-boundary cancellation on both CPUs. The user
   confirms the current file completes before abort is reported. Both compiler
   regression suites pass. Mid-file cancellation
   remains separate work requiring FAT-chain cleanup and source-preservation rules.
4. [ ] Continue helper adoption in the complete game and future features. VI
   already uses the event predicate and cancels to normal mode without losing
   dirty text. BASIC and
   bounded PSG already use cancellation; extend their coverage as features grow.
   Specify resource/display/audio cleanup before inserting checkpoints.

Ctrl-C is optional for every app and most valuable in long-running loops. Short
LED/LCD/date/path/metadata commands need no rewrite just to poll it. Apps with
their own event loops use the event predicate; they must not add a competing
input consumer. Share helpers rather than replacing working app architecture.

## Accepted Milestone And Follow-up Coverage

### Close the current follow-up milestone

Status: accepted on both CPUs, 2026-11-28, after the user reports the examples
working. The original INPUT/BENCH/GAME and COPY/MOVE file-boundary milestone is
also accepted. New TYPE/HEXDUMP/procedural-VERA checkpoints pass automated tests
with both compilers and the focused physical checks below on **each CPU**. Exact
latency measurements, adverse-I/O stress and future app adoption remain separate
follow-ups; they do not require holding this bounded milestone open indefinitely.

Use current staged OS/UTILS binaries. Copy the prepared ASCII fixture
`output/tests/control/hardware/CTRLC.TXT` to the SD root (32,768 bytes). Existing
small BASIC examples can finish too quickly for a useful manual TYPE check.

| Command | Check |
| --- | --- |
| `UTILS\INPUT ABORT` | Run once with serial Ctrl-C, once with PS/2-keyboard Ctrl-C; both return to shell |
| `TYPE \CTRLC.TXT` | Cancel while output is active; one abort report, return code 1, subsequent SD read works |
| `UTILS\HEXDUMP \GAMES\VBITMAP.BIN 38400` | Cancel during output; same close/abort behavior |
| `UTILS\VERA BITMAP BARS` | Cancel generation; text geometry/colors/prompt restored |
| `UTILS\VERA BITMAP CHECKER` | Cancel generation; same recovery |
| `UTILS\VERA TILE SCROLL` | Cancel during the visible scroll; text/scroll state restored |
| `UTILS\VERA SPRITE BOUNCE` | Cancel during visible animation; sprite hidden and text restored |

Alternate serial and PS/2 Ctrl-C across the output/graphics cases after testing
both input sources with INPUT ABORT. If a short demo finishes before the key is
processed, repeat it; normal completion does not demonstrate cancellation.
TYPE/HEXDUMP/VERA cancellation should report once and set return code 1 (inspect
with `STATUS` before another transient command changes it). After cancellation,
check shell typing/cursor and run DIR/ECHO normally. Finish with
`UTILS\HEXDUMP \CTRLC.TXT 64` without cancelling to verify a fresh launch does
not inherit the abort latch and SD access remains usable.

- [x] 6502: focused current-follow-up hardware checks accepted, 2026-11-28.
- [x] Z80: focused current-follow-up hardware checks accepted, 2026-11-28.

### Existing baseline and optional extended coverage

User hardware testing confirms Ctrl-C delivery through serial/adapter input,
BENCH cancellation and corrected LED behavior, and GAME load/play/exit with
text-console recovery. The user accepted the completed milestone after the VERA
verification fixes. Normal GAME works on both CPUs; `/verify` is also accepted.
See [the VERA investigation](hardware/VERA_6502_MMIO_INVESTIGATION.md) for the retained
compiler and transport evidence. Exact timing bounds and every stress/failure
permutation have not been measured on both boards.

Run `make test_control` with the Windows cc65/sim65 toolchain. It executes the
actual portable input/control/resource/upload C code with deterministic fake
devices under sim65, not a whole-board emulator. Tests cover all 256 adapter
types, fairness, null input, UART Ctrl-C/CSI, console read-ahead, a broken adapter,
false positives, latching, resource cleanup, and upload ownership. Full target
builds and memory checks remain required.
Additional cases exercise a full 38,400-byte/three-bank load, registration
failure without publishing an ID, display-state restoration, and both CPU
marker backends preserving unrelated UART bits and the original LED state.
The actual game entry point is also tested with fake OS/VERA devices for Q,
Ctrl-C during play/loading, default/root and explicit relative paths, read
errors, truncated assets, closed handles, and restored console state.

- [x] On each physical CPU, run `UTILS/INPUT abort`, press serial Ctrl-C, repeat
  with the adapter keyboard, then type a shell command. Repeat launches to
  verify cancellation does not carry into the next app.
- [ ] Repeat `INPUT chars/snes/mouse` with Ctrl-C from either source, including
  idle controllers/mouse and simultaneous traffic.
- [ ] Cancel `BENCH file <file> 1000` and block/dir/math loops. Verify markers
  return to idle and subsequent file/directory commands work. Polling overhead
  is now part of measured benchmark timing; compare like builds.
- [ ] Cancel allocated/raw `BANK LOAD` and VERA loads/uploads with a large file.
  Compare catalog/pool counts, inspect documented retained raw/VRAM bytes, and
  verify subsequent SD access.
- [ ] Cancel the game during loading and play; verify text colors, cursor,
  normal typing, and bank counts. Recheck Q/Start exits too.
  Use `GAMES/GAME` with the generated assets from the matching
  staged SD tree; no external artwork is required.
- [ ] Measure latency under input load and I/O stalls. No absolute wall-clock
  guarantee applies while a lower-level I/O call is blocked: cancellation waits
  for the next checkpoint. UART/adapter queue capacities still apply.

Shell line-editor Ctrl-C, blanket cancellation for all utilities, transactional
file rollback, and interrupt-driven termination are not implemented by this
slice. Unconsumed ordinary input is not globally flushed on exit.

## Historical Reference

CP/M traditionally treated Ctrl-C as a warm-start escape to the command
processor. MS-DOS checked Ctrl-C/Ctrl-Break during console I/O and other DOS
calls, then dispatched its Ctrl-C handler. JRE8BOS uses the safer cooperative
part of that user experience because transient apps own their resources.

- [CP/M 2.2 reference](https://bitsavers.org/pdf/xerox/820-II/9R80448_820-II_CPM_2.2_Reference_Jun82.pdf)
- [MS-DOS 2.0 syscall notes](https://github.com/microsoft/MS-DOS/blob/main/v2.0/source/SYSCALL.txt)
