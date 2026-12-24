# Whole-System Emulator Plan

Status: accepted as good enough for current 6502/Z80 development and existing
VGA workloads by user direction, 2026-12-23. Emulator work is done for now.
Implemented scope includes real guest boot, peripherals, clocked VGA/audio/FX,
installed-board compatibility profiles, snapshots/debug/replay and desktop
delivery. The known Z80 VERA read limitation and other accuracy boundaries
remain documented; resolving them is not a prerequisite for this acceptance.
Both CPUs default to the user-confirmed 10 MHz. Clock/window/input/ROM/SD/stage
preferences persist per CPU; CPU selection restarts the emulated system and
serial is hidden unless enabled. See the emulator README for settings controls.
The goal is an emulator of JRE8BOS hardware, booting unmodified
guest ROM, `STAGE0.BIN`, `SYSTEM.BIN`, and `.COM` programs from an SD image.
See [delivery overview](SOFTWARE_DELIVERY_PLAN.md) for sequencing.

Planning update: 2026-12-23. The preceding implementation phase is closed;
accepted behavior, independent checks and deferred boundaries are recorded in
[emulator work status](../emulator/docs/WORK_STATUS.md).
See the [emulator guide](../emulator/README.md),
[ordered implementation steps](../emulator/docs/IMPLEMENTATION.md), and
[accuracy matrix](../emulator/docs/ACCURACY.md) for concrete status. Full CPU
conformance beyond existing evidence, additional capabilities and hardware
timing acceptance remain longer-term goals, not the active completion queue.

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

Keep an accuracy matrix in `emulator/docs/ACCURACY.md`: exact CPU/board
variant, source revision, supported features, bus granularity, clock domains,
wait states, known gaps, test evidence, and hardware-trace evidence. Unknown
signals or undocumented timings remain explicit gaps, not guessed completion.

## Ongoing System Feature Parity

Any time new functionality is added to the system, account for it in the
emulator in the same change or a linked, explicit emulator backlog item. This
applies to new CPU boards, peripherals, register/decode changes, firmware
protocols, interrupts, timing, and guest features that exercise previously
unmodeled hardware. Guest-only functionality normally runs unchanged; add an
acceptance workload rather than a duplicate host implementation.

Update affected board profiles, device models, desktop controls where needed,
accuracy gaps, replay/snapshot state, and regression coverage. Record what works
on the emulator and what still needs physical hardware validation. A hardware
feature must never silently disappear from the emulator's scope. Keep this rule
in the project working notes as well as this plan.

## Host Architecture And Proposed Layout

Use a separate top-level `emulator/`, independent of guest toolchains. A small
portable C core with a C-compatible CPU/device interface is the recommended
starting point; evaluate C++ for host UI convenience only after inspecting
candidate cores and build requirements. The initial skeleton selects C11 and
provides a CMake host build plus minimal MSVC/POSIX fallback scripts. SDL remains
a desktop candidate, not an added dependency or final library choice.
Windows is the first host target; keep deterministic core code portable to
Linux/macOS and usable without a display/audio device in CI.

```text
emulator/CMakeLists.txt           Independent C11 host build
emulator/include/jre8emu/         Public host bus/device/board/machine interfaces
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
output/emulator/images/<cpu>/             Generated disk images and overlays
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

## Commander X16 Reuse Assessment

Module-specific reference: the user identified
[jburks/vera-module](https://github.com/jburks/vera-module). Its `rev4-clean`
baseline is pinned and compared in [SPI review](hardware/VERA_SPI_REVIEW.md). Prefer
that reference for this module while separately auditing potential X16 emulator
reuse. The flashed FPGA image still needs identification.

Follow-up: the current X16 SPI model and original VERA RTL use Select/Slow/
Auto-TX bits 0/1/2. The current guest SD driver uses different slow/Auto-TX
constants; this is a suspected guest bug or unknown module-version difference,
not grounds to assume the guest is authoritative. See
[SPI review](hardware/VERA_SPI_REVIEW.md) for source links, timing limits and reuse tradeoffs.

Reviewed 2026-11-23: [X16Community/x16-emulator](https://github.com/X16Community/x16-emulator)
is a credible source of reusable components. Its
[root license](https://github.com/X16Community/x16-emulator/blob/master/LICENSE)
permits source/binary redistribution and modification under BSD 2-Clause terms:
retain copyright, conditions, and disclaimer in source distributions and
reproduce them in binary distribution documentation/materials. A modified fork
is therefore permitted under these terms. Before importing code, audit every
selected file and transitive dependency for its own notices/terms; the root
license is not a substitute for that inventory. Do not assume X16 ROM images,
bundled disk contents, or FPGA RTL have the emulator's license.

Decision: evaluate only VERA-related code for reuse behind JRE8BOS interfaces,
with a pinned upstream revision and a small documented patch set. Video,
PSG/PCM, SPI and possibly SD support are the candidates. No whole-X16 fork or
reuse of its CPU/board/RTC is planned. Select CPU cores independently for exact
variant and bus-phase fidelity. The architecture must support Z80 and future
CPU boards without inheriting X16-specific hardware.
No upstream code is imported and no revision is selected by this assessment.

| Candidate | Reuse decision and required work |
| --- | --- |
| VERA video | Strong candidate. The inspected `src/video.c` identifies BSD 2-Clause licensing and VERA version 47.0.2, includes FX state, and mixes rendering with SDL/input/debugger dependencies. Extract the device boundary and compare its registers/features/timing to the installed JRE8BOS FPGA image; do not enable unsupported extensions. |
| VERA PSG/PCM | Audit as shared device candidates for every CPU profile. Inspected `src/vera_pcm.c` identifies BSD 2-Clause licensing. Verify installed-version FIFO/sample/IRQ semantics and separate virtual-time advancement from host audio rendering, including mute/headless operation. PSG dependencies and notices still need inspection. |
| VERA SPI/SD | Evaluate command coverage, register behavior, busy timing, and raw disk-image handling before adopting. Preserve actual guest FAT and boot execution; do not inherit X16 host-filesystem interception. Source/license audit remains open. |
| 65C02 | Not selected for reuse. Previous inspection found instruction-batched timing; select a core independently against W65C02S bus-phase requirements. |
| SDL/controller/debugger support | Reference only in the current scope. Build our host frontend around three windows, PS/2 through ATtiny, UART focus routing, four SNES ports, and bank-aware inspection. |
| X16 memory map/banking/RTC/VIA/SMC | Do not adopt as JRE8BOS board models. Implement the actual decoder/MMU, MCP7940N, 8255, UART, and adapter wiring from this repository. An upstream device can only substitute after exact-part/protocol/timing equivalence is established. |

The inspected [CPU implementation](https://github.com/X16Community/x16-emulator/blob/master/src/cpu/fake6502.c)
executes addressing/operation handlers and then adds instruction cycle counts.
The inspected [main loop](https://github.com/X16Community/x16-emulator/blob/master/src/main.c)
calls `step6502()` before advancing several peripherals by the elapsed count.
This is evidence of instruction-batched scheduling, not proof that device
accesses occur at the correct individual bus phases. The README's VERA accuracy
claim does not establish whole-board cycle accuracy. Require timestamped actual
bus accesses, dummy cycles, wait/reset/IRQ sampling, and independently verified
peripheral interleaving; replace or extend the CPU/scheduler if necessary.

Before integration, pin a commit, record hashes and file/dependency licenses,
build an isolated VERA/register/audio test harness, and compare behavior against
the authoritative installed-version documentation/RTL and independent vectors.
Keep reused VERA models CPU-independent so 65C02, Z80, and later boards share
one tested device implementation. Headless execution must advance every device
even when no frames or audio samples are presented to a host device.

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
| MCP7940N RTC | Open-drain I2C, full installed-part register behavior, date/time/SRAM, oscillator/status/battery/MFP, alarms/calibration/power-fail state | Start/stop/ACK edges, clock progression, deterministic power/reset policy, register side effects and documented timing; unimplemented features remain accuracy gaps |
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

## Whole-Board Acceptance: RTC And 8-Bit Banking

All installed hardware remains in scope even when current OS software does not
exercise it. Maintain a per-board checklist of CPU, decode/MMU, RAM/ROM, UART,
8255s, LCD/LEDs, RTC/I2C, adapter/input, VERA video/audio/SPI/SD, clocks, reset,
and IRQ routing. Passing boot or drawing the correct image does not establish
that the system is accurate. Unimplemented registers, electrical behavior, or
timing stay visible in the accuracy matrix until verified.

For the MCP7940N, use the installed-part datasheet and
[current RTC wiring](completed/RTC_PLAN.md), not a generic host clock:

- [ ] Exercise the actual 8255/74LS07 open-drain drive and separate sense pins,
  address `0x6F`, START/repeated START/STOP, ACK/NACK, pointer/sequential accesses,
  bus recovery, and shared-port coexistence with LCD and the input adapter.
- [ ] Verify BCD calendar registers, supported hour modes, leap-year and date
  rollovers, oscillator start/stop/status, VBAT enable, writable/status-bit
  semantics, 64-byte SRAM, alarms, MFP modes, calibration, and power-fail/restore
  timestamps against the datasheet. Match actual MFP wiring at board level;
  do not invent a CPU interrupt connection.
- [ ] Separate CPU reset, main-power removal, battery retention, and full cold
  start. Define deterministic initial state and explicit virtual powered-off
  elapsed time. Persist battery-backed state across sessions when configured;
  host wall time must never silently enter deterministic replay.
- [ ] Run unchanged `DATE` and `UTILS/I2C`, verify SRAM read/write restoration,
  and exercise FAT timestamps. Test absent/stopped/invalid RTC behavior and the
  guest's `1980-01-01 00:00` fallback, plus rollover and reset/power fixtures.

For banking on the current 65C02 and Z80 boards, derive behavior from active
CPU GAL sources and [JRE8MMU.PLD](../src/firmware/MMU/Common/JRE8MMU.PLD)
revision 10, with separate board decode profiles:

- [ ] Model the physical 512 KiB SRAM and its aliases: 32 banks of 16 KiB,
  window `$4000-$7FFF`, D1-D5 bank select, D6 window enable, and D0 set-only
  ROM disable until reset. Implement actual selected-write latch edges and
  reset behavior. Decode addresses/readback/unmapped behavior come from each
  board's active GAL rather than assumed register semantics.
- [ ] Model CPU-local RAM/ROM selection during reset and ROM reclaim. Outside
  the bank window, SRAM upper-address mapping follows the equations. Low-bank
  mappings can alias fixed SRAM; they are not separate copies. Reserved app/OS
  banks are guest software policy, not host-enforced hardware access restrictions.
- [ ] Verify all bank selections and enable/disable transitions, boundary
  accesses at `$3FFF/$4000/$7FFF/$8000`, fixed-memory aliases, ROM writes and
  reclaim, reset after bank selection, execution immediately after control
  writes, and each CPU's bus side effects. Check IRQ entry/stack behavior under
  mapping using dedicated fixtures even when the OS normally polls.
- [ ] Run unchanged `BANK VERIFY`, allocation/free, file-to-bank load, object
  reads across bank boundaries, and the game/resource workflow on both boards.
  Verify prior mapping restoration and include all physical banks plus MMU
  latch state in snapshots/replay. Compare equations and independent bus vectors
  now, then captured hardware transitions when access returns.

Future 8-bit CPU boards receive their own banking/decode acceptance cases when
their hardware is defined. No X16 banking implementation is evidence that a
JRE8BOS board passes these gates.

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

The default desktop layout opens three separate windows: VERA, serial I/O,
and the miscellaneous front panel. Docking is optional. Keyboard and mouse
input go to the emulated PS/2 devices only while the VERA window is selected
and focused. Serial typing/paste goes through the UART only while the serial
terminal has input focus; front-panel controls must not inject guest keys.
Translate physical host key transitions into PS/2 make/break sequences and
relative mouse movement into the installed mouse protocol. Preserve adapter
translation, modifiers, typematic behavior, supported commands, and queue limits
for each accuracy tier; do not inject host text directly into the OS input ABI.
Provide a visible mouse-capture state and a configurable release shortcut that
never reaches the guest. Release held keys/buttons on focus loss and clear
pending host motion, accounting for the releases through the emulated protocol.

Play VERA PSG/PCM output through the PC's selected/default audio output device
(normally its speakers), without requiring a separate audio window. Provide
host volume/mute controls without changing guest registers. Losing display focus
does not stop the machine or its audio; pause and turbo audio policy must be
explicit, with no changes to virtual device timing.

## SNES Controller Input

Recommend host USB gamepads as the primary controller source, with configurable
keyboard mappings as a fallback when no controller is available. A USB SNES-style
pad can use the same host mapping path if the OS exposes it as a gamepad; physical
SNES electrical passthrough is not required for the first release.

- [ ] Expose four virtual SNES ports, matching ATtiny adapter device IDs 1-4.
  Bind each port explicitly to a host controller or keyboard profile; preserve
  bindings where possible and show disconnected/unassigned ports on the panel.
- [ ] Map D-pad and B/Y/Select/Start/A/X/L/R explicitly. Show SNES button names
  and physical positions in the mapping UI; host button labels can differ.
  Analog-stick-to-D-pad mapping is optional, with configurable deadzone.
- [ ] Keep the electrical controller's active-low latch/shift behavior distinct
  from the adapter's active-pressed 12-bit event mask. In firmware-execution
  mode, host state drives the virtual controller pins; firmware polls and emits
  messages. In protocol-model mode, reproduce firmware sampling, state-change
  messages, and queue/backpressure behavior through the real host interface.
  Neither mode bypasses the adapter by writing directly to guest app state.
- [ ] Enable controller and keyboard-controller input while VERA has focus by
  default. Release held controls on focus loss, disconnect, or reassignment.
  Offer explicit background-controller input as an opt-in setting.
- [ ] Make keyboard-controller mode explicit: consume its assigned keys so one
  press does not also type through PS/2. Keep normal PS/2 typing available when
  that mode is off. Include a documented, editable default binding profile.
- [ ] Timestamp and record normalized controller changes in virtual time for
  replay. Test all 12 buttons, simultaneous presses, all four ports, release,
  reconnect, focus changes, and adapter queue overflow. Validate with
  `UTILS/INPUT SNES` and the existing game demo on both current CPU profiles.

## First Development Slices Without Hardware

Work can start now without waiting for board access. Use existing source,
decoder equations, firmware, ROM images, and staged SD trees as evidence;
record unresolved wiring/version/timing questions instead of inventing answers.
The existing milestone list remains the overall acceptance sequence.

1. [ ] Inventory the current manufactured-PCB 65C02 profile first, followed by
   Z80. Capture source revisions, artifact hashes, maps, clocks, reset/banking,
   IRQ wiring, and peripheral connections. Use active platform and decoder
   sources over retired VIA/direct-SNES wiring. Create the accuracy matrix with
   unknowns marked; defer physical captures until hardware is available.
2. [ ] Establish the independent host build and headless runner. Audit reusable
   CPU cores and desktop dependencies for licenses and bus timing interfaces
   before selecting/pinning them. Add virtual time, bus tracing, RAM/ROM/MMU,
   and the first CPU/UART slice. Acceptance: reset reaches real ROM diagnostics
   and serial input/output, with repeatable traces.
3. [ ] Implement VERA's actual SPI interface, SD protocol, and reproducible FAT
   images from the staged tree. Acceptance: the unmodified ROM loads
   `STAGE0.BIN` and `SYSTEM.BIN`, reaches the shell, lists files, and launches a
   diagnostic. Repeat on Z80 before calling shared boot behavior complete.
4. [ ] Add the three desktop windows around the same core, starting with VERA
   text output, UART terminal, and register-driven LEDs/LCD. Add adapter PS/2
   input and four SNES ports, RTC, graphics, and speaker audio incrementally.
   Acceptance: focus routing, input diagnostics, front-panel diagnostics, and
   the current game work with unchanged guest binaries on both boards.
5. [ ] Expand independent CPU/device timing tests, deterministic replay, and
   bus traces while hardware is unavailable. Maintain separate functional,
   timing-implemented, and timing-verified status. Collect physical comparison
   traces when access returns; keep unsupported future-board details open.

Each slice must produce a runnable result and documented remaining gaps. The
first useful deliverable is real ROM serial boot, followed by SD-to-shell boot;
complete VERA rendering and full cycle verification are later acceptance gates.

## Milestones And Evidence

1. [ ] Inventory exact board revisions, clocks, firmware, maps, and unknowns.
   Select host toolchain/UI and audit candidate core licenses/timing interfaces.
2. [x] Establish the initial headless scheduler, one CPU adapter, RAM/ROM/MMU,
   UART, and bus trace format. Validate reset and ROM diagnostic execution.
   Initial functional models/fixtures pass; complete timing acceptance remains open.
3. [ ] Add VERA registers/SPI/SD and generated FAT images; boot unmodified ROM
   through stage zero to the resident shell. Do not use host file shortcuts to
   skip FAT or stage loading. Repeat for the other current CPU board.
   Both 65C02 and Z80 now boot and run DIR/DATE/BANK VERIFY. Functional boot
   acceptance passes; broader SD protocol and timing acceptance remain open.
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
