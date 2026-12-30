# Long-term roadmap

Updated 2026-12-24. This page owns **architectural direction and large deferred
milestones**, not current tasks, progress logs or repeating acceptance checklists.
[NEXT_WORK](NEXT_WORK.md) is the ordered backlog; [WORK_STATUS](WORK_STATUS.md)
is the current acceptance record. Older design/budget snapshots and superseded
checklists remain in the [planning archive](completed/planning/README.md).

## Shared architecture

Retain a minimal boot ROM and stage0, a bounded resident SYSTEM with OS vectors,
and native CPU-specific COM binaries built from portable C and measured private
kernels. BASIC remains an accessible language implementation; native games/apps
use shared services directly without interpreter or BASIC-overlay overhead.
Keep device/ownership/cancellation policy behind reusable contracts and thin CPU
transports. [Architecture](ARCHITECTURE.md), [ABI](ABI.md), [SDK](SDK.md).

## Applications and language

- Grow BASIC only through explicit language semantics and measured memory/runtime
  budgets. Its integer milestone is accepted. Check GW-BASIC 3.23 ASCII source
  against the [compatibility matrix](basic/BASIC_COMPATIBILITY.md) and preserve
  board extensions. Real math, structured source and storage need measured designs.
- Maintain one buffer/save/view/search/undo core behind modal VI and modeless EDIT.
  Grow bounded editing and interaction within explicit memory/latency budgets.
- Continue native games from BRICKRUN's shared input, dirty rendering, audio and
  cleanup rules and [declarative game-defined settings](games/GAME_SETTINGS.md).
  Richer strings, mappings and graphical settings screens need separate contracts.
- Build on the accepted [MODPLAY controls](completed/audio/MODPLAY_CONTROLS.md).
  The shared picker now serves EDIT and MODPLAY; VI remains keyboard-only.
  The [PCM and sample preparation review](audio/MODPLAY_PROFILE.md#rate-and-source-detail-review)
  keeps the accepted defaults. Streaming, formats, effects, a tracker and background audio remain
  independent milestones. Background music needs a worst-case audio/game CPU
  budget and shared input/ownership policy.
  Current standalone rates do not prove adequate spare game time.

## Resident System Growth Options

Measure optional link units, resident versus app-local services, copy overhead,
BSS/stack and bank ownership before expanding the resident image or adding a
new ABI. Keep code-size growth visible. Banking and private overlays already
exist; compression needs an end-to-end copy/decode benchmark, not just a size ratio.

## Memory Banking And ROM Removal

Retain current reclaim/bank-map ownership and descriptor/range checks. Future
ports must document address spaces and serialized formats explicitly. Wider
native addressing does not automatically justify changing every shared structure.
BASIC format-17 prefix reuse is app-local and depends on its checked immutable
code/mutable-prefix contract; it is not a generic mapper feature.

## Console/Input/Output Routing

Preserve polled UART/adapter operation, bounded input retention and loss recovery.
Standalone serial Escape now uses accepted bounded raster-clock lookahead;
[ownership and timing](sdk/SERIAL_INPUT.md) remain explicit. More shell history/completion, batch
files, pipes and process/stream abstractions are later designs. Sector-boundary
COPY/MOVE cancellation and shared write/append/range services are delivered,
with [publication/cleanup contracts](sdk/FILE_WRITE.md). BASIC write channels
remain a separate language slice.

## VERA Hardware Commands

Maintain tested text/bitmap/sprite/PSG/PCM services. The installed R48.156.1
binary and SPI behavior are identified; source-revision and physical accuracy
limits remain [recorded boundaries](hardware/VERA_SPI_REVIEW.md), not an active
completion task or blanket claim of missing features. Expand VRAM allocation, tiles and asset
formats only with explicit ownership, bounds and cleanup budgets.

## Game Controller Input

Keep keyboard, mouse and SNES behavior consistent across CPUs. Reuse shared
state reduction and settings, preserve raw/translated ordering and recovery,
and test sustained traffic when changing polling/timing. Do not recreate
per-game device drivers or redraw entire screens for ordinary menu changes.

## CP/M And DOS Alignment

Retain familiar shell conventions where useful without implying binary DOS or
CP/M compatibility. True compatibility requires a separately chosen ABI/runtime,
loader, filesystem and executable-format target; names alone are not compatibility.

## Additional Processor Ports

Stage 6809 first, then 8088; 8086/68000 follow explicit compiler/ABI/addressing
choices. Each port needs linker/startup/maps, vectors/syscalls, device transports,
serialized-layout checks, representative apps and scoped physical evidence.
Preserve the C/native SIEVE baseline for equal-clock and crystal comparisons;
do not tune emulator instruction timing to one workload. [Toolchain plan](toolchains/PLANNED_CPU_TOOLCHAINS.md).

## Interrupts

Current physical boards have no CPU IRQ wiring. Implementation needs agreed
source wiring, resident vectors after reclaim, dispatch/acknowledgment ownership
and bounded handlers. Start with a forced diagnostic source, then UART/adapter.
Do not enable interrupts incidentally. [Interrupt design](hardware/INTERRUPT_ARCHITECTURE.md).

## Hardware and in-system programming

Backplane/board work has its own staged electrical bring-up. CPLD programming
uses the existing external JTAG header; on-board GAL programming is excluded.
ATtiny ISP from an app needs reset control, corrected routing, stopped polling
and an external recovery path. [Requirements](hardware/IN_SYSTEM_PROGRAMMING.md).

## Emulator and host technology

Feature development remains paused; existing deterministic tests remain usable.
Accuracy/conformance limits belong in the [accuracy record](../emulator/docs/ACCURACY.md).
Retain one C core. Future C# presentation, bounded Rust ownership components or
Wasm use the [recorded prototype gates](audit/CODE_AUDIT_TECHNOLOGY.md), not duplicate
device models or an unmeasured rewrite.

## General Cleanup Items

The all-area audit is complete. Continue ordinary reuse, provenance, readable
contracts and measured performance/memory review under [DEVELOPMENT](DEVELOPMENT.md).
Retain independent test oracles and intentional CPU bus differences. Resolve
known source/license gaps honestly; validation stays change-specific and
cost-conscious. These are standing practices, not a second open audit queue.
