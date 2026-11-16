# Whole-System Emulator Plan

Status: proposed. The goal is an emulator of JRE8BOS hardware, booting unmodified
guest ROM, `STAGE0.BIN`, `SYSTEM.BIN`, and `.COM` programs from an SD image.
See [delivery overview](SOFTWARE_DELIVERY_PLAN.md) for sequencing.

## Scope And Accuracy Contract

Emulate one selected CPU board per machine instance, sharing peripheral models.
This project supports several alternative CPU cards; it is not assumed to be a
multicore system with every CPU installed simultaneously. Start with the actual
W65C02S/65C02 and Z80 boards. Add MC68B09P, 8088, 8086, and 68000 as their
hardware maps and toolchains become defined, preserving separate variant rules.

The final target is cycle accuracy for all CPUs and peripherals. Track three
distinct milestones per component: functional behavior, documented timing
implemented, and timing verified against independent tests or hardware traces.
An instruction interpreter reporting a cycle total is insufficient: bus
reads/writes and peripheral side effects must occur at their real cycle/phase.
Early functional builds are useful but must not be labeled cycle accurate.

Keep an accuracy matrix in proposed `emulator/docs/ACCURACY.md`: exact CPU/board
variant, source revision, supported features, bus granularity, clock domains,
wait states, known gaps, test evidence, and hardware-trace evidence. Unknown
signals or undocumented timings remain explicit gaps, not guessed completion.

## Host Architecture And Proposed Layout

Use a separate top-level `emulator/`, independent of guest toolchains. A small
portable C core with a C-compatible CPU/device interface is the recommended
starting point; evaluate C++ for host UI convenience only after inspecting
candidate cores and build requirements. A CMake host build and SDL desktop
frontend are candidates, not added dependencies or a final library choice.
Windows is the first host target; keep deterministic core code portable to
Linux/macOS and usable without a display/audio device in CI.

```text
emulator/CMakeLists.txt           Independent host build, if selected
emulator/src/core/               Scheduler, bus transactions, machine state, tracing
emulator/src/cpu/                Thin adapters for each exact CPU variant
emulator/src/machines/           65C02/Z80 board profiles; future board profiles
emulator/src/devices/            VERA, UART, 8255, LCD, RTC, SD, input adapter, MMU
emulator/src/frontend/desktop/   Serial terminal, VERA view, front panel, debugger
emulator/src/frontend/headless/  Batch boot, replay, screenshots, trace comparison
emulator/third_party/            Pinned reusable cores and required license notices
emulator/tests/                  CPU vectors, device tests, board boot/replay tests
emulator/tests/traces/           Small documented hardware captures/expected bus events
emulator/docs/                   Build/use, board profiles, accuracy matrix, debug guide
scripts/create_sd_image.*        Build raw FAT images from output/sd/<cpu>/
output/emulator/                 Host build/test products
output/images/<cpu>/             Generated disk images and overlays
```

Do not relocate `src/platform/`, `src/drivers/`, or firmware into this directory.
The emulator models hardware below those guest drivers; linking the OS drivers
as fake devices would hide the defects it is intended to detect. Shared public
register definitions or protocol constants can be factored into freestanding
headers after an audit; do not turn guest drivers into host dependencies.

Board profiles derive from active decoder/MMU sources, platform code, and
validated wiring. Documentation contains older revisions, so resolve conflicts
explicitly. For example, current code uses 6502 VERA base `$FE60` and Z80 port
base `$60`, but decode aliases and accessible offsets must come from actual
hardware, not an assumed Commander X16 memory map.

## Scheduler And CPU Cores

- [ ] Define timestamped bus operations: address, data, read/write, memory/I/O,
  active byte lanes, cycle phase, wait/ready, interrupt acknowledge, and reset.
  Distinguish reads with side effects from debugger inspection.
- [ ] Use integer/rational virtual time across CPU, VERA, UART baud, RTC, and
  input clocks; avoid floating-point drift. Specify deterministic ordering for
  coincident edges. One host thread owns emulated state initially; UI/audio
  consume snapshots or buffered output.
- [ ] Advance to the next CPU bus phase/device deadline, apply line changes,
  then sample them at the documented CPU phase. Preserve clock ratios, access
  latency, ROM overlay transitions, unmapped reads, and contention where real.
- [ ] Evaluate CPU core reuse by exact variant, license, bus callbacks at the
  needed phase, reset/IRQ fidelity, test coverage, and maintenance. Pin versions
  and record modifications. A core with only instruction-granular callbacks
  may bootstrap functional work but cannot satisfy the final timing contract.
- [ ] Keep turbo mode on the same scheduler with host throttling disabled.
  Never change emulated cycle counts to match monitor refresh or audio pacing.

CPU-specific verification requirements:

| CPU | Required distinctions and timing coverage |
| --- | --- |
| W65C02S | Correct CMOS instruction set and decimal flags, reset/IRQ/NMI, WAI/STP where applicable, page crossings, dummy accesses, read-modify-write bus behavior, RDY behavior |
| Z80 | Prefixes/flags including undocumented behavior required by software, M1/refresh, memory vs I/O cycles, WAIT, HALT, interrupt acknowledge and IM 0/1/2, NMI and EI delay |
| MC68B09P | Correct 6809 instructions/indexing and timing, IRQ/FIRQ/NMI, stack bus sequences, sync/wait behavior, board E/Q timing |
| 8088 | 8-bit bus, instruction prefetch queue and execution/bus overlap, wait states, byte ordering, interrupt acknowledge and reset |
| 8086 | Separate 16-bit bus/byte lanes and alignment, prefetch/bus overlap, waits, interrupts; not merely an 8088 with fewer cycles |
| 68000 | Exact original variant, big-endian byte lanes, bus cycles and waits, autovectors/interrupt acknowledge, exceptions/address errors and reset |

The goal remains all listed CPUs. Undefined future board profiles are blockers
for claiming whole-board accuracy, not reasons to silently omit those CPUs.

## Peripheral Backlog

| Device | Functional work | Timing and validation required |
| --- | --- | --- |
| RAM/ROM/MMU | Reset overlay, reclaim, 16 KiB bank window, app/OS banks, decode aliases | Actual GAL/CPLD equations, latch edges/reset, access/wait timing, no guessed map |
| 16550 UART | Register aliases/DLAB, RX/TX, FIFOs, line/modem status and IRQ; LEDs from MCR bits | Baud/character deadlines, FIFO/IRQ behavior, error/overrun cases, configured clock |
| 8255 | Mode/direction control, port reads, bit-set/reset and shared pins | Pin-level transitions and readback, mode-change effects, LCD/input/I2C coexistence |
| HD44780 LCD | Actual bus width/geometry, initialization, DDRAM/CGRAM, cursor/display commands | Enable edges, nibble sequencing, busy flag/read direction, instruction deadlines |
| LED panel | UART MCR-driven LEDs and any profile-specific indicators | Real register/pin state and polarity; LED UI must not bypass UART semantics |
| MCP7940N RTC | Open-drain I2C, date/time/SRAM, oscillator/status/battery/MFP | Start/stop/ACK edges, clock progression, deterministic power/reset policy, optional calibration/alarm coverage |
| ATtiny adapter | CPU-paced latch/clock/data/READY and bounded event queue | Packet framing, edge timing, backpressure/overflow, PS/2 and SNES behavior; firmware tier below |
| VERA SPI/SD | Register transfers, raw SD command/response/data/error behavior | Busy/transfer deadlines, initialization, card addressing mode, block writes and error injection |
| VERA video | Actual installed register set, VRAM/address ports/increment, text/tiles/bitmap/sprites/palette/scroll | Raster/pixel clocks, IRQ/status timing, bus access arbitration, rendering fetch/latch timing and version-specific behavior |
| VERA audio | PSG and PCM/FIFO where present, output buffering | Oscillator/noise/envelope rules as applicable, sample/FIFO deadlines, IRQ/status and resampling separated from device time |
| Future board glue | Wait/ready, IRQ routing, timers, bus width adapters | Match each actual card rather than importing a generic PC or Commander X16 chipset |

For the input adapter, implement two explicitly labeled tiers: a deterministic
host-protocol model for early boot/game tests, then instruction/cycle-accurate
ATtiny861A firmware execution with attached PS/2 keyboard/mouse and four SNES
ports if full-system accuracy includes its internal CPU. Use the existing
`src/firmware/Input/` binary, not a separate invented firmware implementation.
If the selected AVR core cannot model required instructions/timers/pins, record
that gap and extend/replace it before claiming this tier complete.

VERA is a programmable device with version-sensitive behavior. Audit the actual
module, FPGA image, register decoding, clocks, SPI interface, and RTL availability
before selecting a software model or RTL co-simulation. The
[Commander X16 VERA reference](https://github.com/X16Community/x16-docs/blob/master/X16%20Reference%20-%2009%20-%20VERA%20Programmer%27s%20Reference.md)
describes an X16-specific fork with additions; it is a reference, not proof that
the attached JRE8BOS module implements every listed feature. If software modeling
cannot establish fetch/arbitration timing, evaluate pinned RTL co-simulation
against measured traces. Track this as a separate dependency and build cost.

Do not treat SD and RTC as zero-delay host file/time calls. Disk images provide
sector content beneath the real SPI/SD protocol. RTC uses virtual time by default
with an explicit initial date/time; optional wall-clock synchronization is a
separate mode excluded from deterministic replay.

## Desktop Views And Debugging

Provide three independently dockable or separate windows (single-window layout
also supported), all observing the same machine instance:

1. Serial terminal: proper guest baud/data framing beneath presentation,
   keyboard/paste input, bounded transmit queue, capture to file, and reset/boot
   output preserved. Distinguish serial typing from emulated PS/2 typing.
2. VERA display: correct guest aspect/resolution, scaling, screenshots, audio,
   keyboard focus, mouse capture/release, SNES-to-host-controller/key mapping.
3. Front panel: live LEDs, LCD characters/custom glyphs/backlight if wired,
   reset/power controls, input port state, SD activity, virtual time and speed.

Keep host UI controls outside the emulated hardware model. Add pause, cycle/bus
step, instruction step, break/watchpoints, disassembly, registers, bank-aware
memory inspection, VRAM/sprite/tile viewers, IRQ/pin states, and trace export.
Debugger inspection must not pop UART bytes, clear IRQ flags, or advance device
state. Define focus rules so one host keystroke cannot reach both serial and
PS/2 queues unintentionally. Handle mouse capture and disconnect without stuck
guest buttons.

## Milestones And Evidence

1. [ ] Inventory exact board revisions, clocks, firmware, maps, and unknowns.
   Select host toolchain/UI and audit candidate core licenses/timing interfaces.
2. [ ] Establish headless deterministic scheduler, one CPU adapter, RAM/ROM/MMU,
   UART, and bus trace format. Validate reset and ROM diagnostic execution.
3. [ ] Add VERA registers/SPI/SD and generated FAT images; boot unmodified ROM
   through stage zero to the resident shell. Do not use host file shortcuts to
   skip FAT or stage loading. Repeat for the other current CPU board.
4. [ ] Add 8255, LCD, LEDs, input adapter, RTC, VERA text/bitmap/sprites/audio,
   and desktop views. Run `UTILS/INPUT`, LED/LCD/VERA/I2C diagnostics and the
   existing game demo. Document modeled-only versus verified timing.
5. [ ] Execute CPU conformance suites and bus-cycle vectors; compare device
   traces and physical-board captures for SD loops, banking, LCD busy reads,
   UART polling, input transport, and VERA register/raster effects. Test IRQs
   using dedicated fixtures even while production OS interrupts remain disabled.
6. [ ] Complete timing gaps, adapter firmware execution, and version-correct
   VERA timing. Promote accuracy-matrix entries only with evidence.
7. [ ] Add 6809, 8088, 8086, and 68000 adapters/profiles as their boards mature,
   with the same reset, bus, peripheral, boot, and application acceptance gates.
8. [ ] Add versioned snapshots, event replay, batch regression commands, packaged
   desktop builds, build instructions, notices, and an accuracy/limitations guide.

Proposed commands include `make emulator`, `make emulator_test`, and
`make sd_image_6502` / `make sd_image_z80`; these targets do not exist yet.
The independent host build should also work directly without invoking a guest
cross-compiler when prebuilt input artifacts are supplied.

## Regression And Disk Safety Design

- [ ] Create raw FAT images from existing staged SD trees with deterministic
  file placement/metadata where practical; retain normal FAT traversal in guest.
- [ ] Use read-only base images plus writable copy-on-write overlays by default.
  Test FAT writes against disposable images; snapshots include or identify the
  exact overlay state. Do not write back to physical SD media implicitly.
- [ ] Record ROM/SD/firmware hashes, board profile, initial RTC/seed, and timestamped
  external input. Replaying them must reproduce machine-state/frame hashes.
- [ ] Snapshot CPU pipeline/prefetch, all RAM/banks/VRAM, scheduler deadlines,
  device FIFOs/shift registers, pins, RTC, and SD state; reject incompatible
  formats. Saving only registers and RAM is not sufficient.
- [ ] Add headless boot transcript assertions, bank read/write boundaries, SD
  read/write round trips, input packet tests, LCD busy timing, VERA address
  increment/render tests, audio FIFO tests, and BASIC/game replay workloads.
- [ ] Distinguish screenshot equivalence from timing equivalence. Use independent
  CPU vectors and real bus traces to avoid circular validation against the model.

## Questions To Resolve

Which exact CPU parts/revisions and clock rates are installed? Which VERA image
and module revision is authoritative? Are its RTL and redistribution rights
available? Which board decode/wait-state revisions must remain selectable?
Does cycle-accurate scope require ATtiny internals and VERA RTL, or only externally
observable bus behavior? Which host OSes, controller APIs, and packaging formats
are required? Can logic-analyzer captures be collected for acceptance? Should
multiple alternative machines run side by side? Default to one selected board,
Windows first, portable headless core, three optional views, deterministic
virtual time, and explicit accuracy gaps until each component is verified.
