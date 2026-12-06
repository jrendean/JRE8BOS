# Interrupt Architecture and Platform Plan

Date: 2026-10-31

Status: Design plan. JRE8BOS currently uses polling on its 65C02 and Z80 hosts;
CPU interrupts must remain disabled until the resident vector, dispatch, and
hardware-acknowledge work described here is implemented and validated.

## Goals

Interrupts should improve responsiveness without making applications dependent
on a particular CPU or peripheral. The first implementation should provide:

- buffered UART receive without continuous polling;
- prompt servicing of the ATtiny input adapter `READY` signal;
- an optional low-rate system timer for monotonic timeouts and idle/sleep;
- VERA vertical-blank or raster events for graphics applications; and
- a safe path for future expansion-card events.

Interrupts are not initially intended to provide preemptive multitasking,
asynchronous app termination, or filesystem operations in the background.
Ctrl-C remains a cooperative request. FAT, SD, I2C, memory allocation, console
formatting, and other long-running services must never execute inside an ISR.

## Current State

### 65C02

The ROM image contains NMI and IRQ/BRK vectors at `$FFFA-$FFFF`. Its NMI handler
returns immediately, and its IRQ handler only distinguishes `BRK` before
returning. After stage zero disables the ROM overlay, those ROM vectors and
handlers are no longer a dependable resident interrupt path. `SYSTEM.BIN` does
not currently install RAM vectors at `$FFFA-$FFFF`.

Consequently, the resident 65C02 must not execute `CLI` until it has installed
RAM vector targets or fixed trampolines and initialized every enabled source.

### Z80

ROM, stage zero, and `SYSTEM.BIN` start with `DI`. No resident handler is
installed at `$0038`, `$0066`, or through an IM 2 vector table. Reset selects
interrupt mode 0, so software must explicitly select IM 1 or IM 2 before `EI`.

### Peripheral state

- The 16550 is operated by polling and its interrupt enables remain unused.
- ATtiny `ADAPT_READY` is read through the 8255. It is not routed to a CPU
  interrupt input.
- VERA IRQ is unused.
- MCP7940N MFP is used only for explicit square-wave diagnostics; the OS does
  not require a periodic RTC interrupt.
- The 8255 is used in mode 0 and supplies no host interrupt controller.

## Recommended Interrupt Sources

| Logical source | Preferred use | Backplane request | Initial priority |
|---|---|---|---:|
| UART | RX available, line status; TX-empty only when needed | `IRQ0_N` | highest routine source |
| System timer | monotonic tick, timeouts, idle wake | `IRQ1_N` | high |
| ATtiny adapter | queued keyboard, mouse, or controller messages | `IRQ2_N` | medium |
| VERA | vertical blank/raster; later audio-flow events | `IRQ3_N` | medium/low |
| RTC MFP | alarm or optional 1 Hz event | optional `IRQ4_N` | low |
| Expansion GPIO | card-specific event | optional `IRQ5_N` | lowest |
| Fatal hardware | watchdog, unrecoverable power/bus fault | `NMI_N` | emergency only |

This is a logical assignment. Each CPU card must translate these active-low
backplane requests into its native interrupt signaling.

Do not feed the MCP7940N's 32.768 kHz output into a CPU interrupt. If RTC MFP is
used, select an alarm or at most a low-frequency output. A programmable system
timer is preferable for normal OS timing because it is independent of the
battery-backed calendar.

### 16550

The first useful interrupt is receive-data available. The ISR should repeatedly
read the UART Interrupt Identification Register, drain available receive bytes
into a resident ring buffer, record line errors, and stop when no interrupt is
pending. Transmit-empty interrupts should be enabled only while an output queue
contains data; leaving them enabled continuously can create an interrupt storm.

The exact fitted UART's interrupt polarity and `OUT2` gating behavior must be
verified. Do not wire push-pull UART interrupt outputs directly onto a shared
active-low backplane line. Normalize them in the CPU-card or I/O-card CPLD.

### ATtiny input adapter

`ADAPT_READY` is high while messages are queued. It may continue feeding the
8255 PC1 sense input while also feeding a CPLD or inverter that produces
`IRQ2_N`. The CPU ISR should drain a bounded number of four-byte messages into
the existing resident event queue. If more remain, the asserted level requests
another interrupt.

No CPU should decode PS/2 edges directly. The ATtiny already owns the
timing-critical PS/2 interrupt work.

### System timer

A CPU-neutral timer card can use an 82C54 channel output or a CPLD counter. Start
with 100 Hz or lower; 1 kHz is unnecessary overhead on these machines. The ISR
should increment a fixed-width monotonic counter and set deferred-work flags.
Calendar date/time continues to come from the MCP7940N.

### VERA

The useful first event is vertical blank, allowing games to update display
state without tearing. Raster and audio-flow events can follow. The ISR must
acknowledge VERA's pending source before returning and should only update small
queues/flags; VRAM uploads and SD transfers remain foreground operations.

## Common Hardware Strategy

### Self-contained boards

The simplest first implementation is one shared maskable CPU interrupt with a
resident priority dispatcher:

1. Normalize each device request to a safe common polarity.
2. Combine level requests with open-collector/open-drain logic or a CPLD.
3. On entry, read device status in the documented priority order.
4. Service and clear every pending enabled source before returning.
5. Maintain a bounded loop count so broken hardware cannot trap the CPU forever.

A shared line is practical for 65C02 IRQ, Z80 IM 1, and 6809 IRQ. It is less
attractive for x86 and 68000, where the native acknowledge/vector mechanisms
justify a real controller.

Every individual-system PCB remains a supported target; the modular backplane
is not a prerequisite for interrupts. On a standalone PCB, route each device's
request separately to the board's GAL/CPLD or interrupt controller. Also provide
test pads on every raw request and on the final CPU interrupt input. Do not join
push-pull peripheral outputs directly, even when they happen to use the same
polarity.

For a new PCB revision, reserve at least these nets at the programmable logic:

| Net | Direction at logic | Purpose |
|---|---|---|
| `UART_IRQ` | input | 16550 interrupt output |
| `ADAPT_READY` | input | ATtiny queued-input indication; retain its existing 8255 connection too |
| `VERA_IRQ` | input | level-shifted VERA interrupt output |
| `TIMER_IRQ` | input | optional board-local timer |
| `RTC_MFP` | input | optional MCP7940N alarm/low-frequency output |
| `CPU_IRQ` or native equivalent | output | normalized maskable request to the CPU |
| `CPU_NMI` | output or pulled inactive | watchdog/fatal request only |

Fit a pull resistor that holds every CPU interrupt input inactive while the
GAL/CPLD is unprogrammed or in reset. Prefer a 10 kOhm pull-up for active-low
`/IRQ`, `/INT`, `/FIRQ`, and `/NMI`, and a 10 kOhm pull-down for active-high
808x `INTR` and `NMI`. A programmable-logic output may drive the line normally;
the resistor defines the safe state during configuration. Keep an unpopulated
series-resistor footprint (typically 33-100 ohms) between logic and CPU for
debugging or edge damping.

### Modular backplane

Keep `IRQ0_N` through `IRQ3_N`, `NMI_N`, and optional `INTACK_N` on the
backplane. Interrupt request lines must be open-drain/open-collector, or feed a
card-local CPLD input; unrelated push-pull outputs must never be tied together.
Each line needs one pull-up in the system, not one strong pull-up per card.

The preferred CPU-card CPLD functions are:

- input polarity normalization and synchronization where required;
- interrupt mask and pending registers;
- fixed priority encoding;
- latching of short edge events;
- a software-force register for testing each handler;
- CPU-native acknowledge generation; and
- optional vector-byte generation for Z80 IM 2, x86, or 68000 vectored modes.

Suggested controller registers are `INT_PENDING`, `INT_MASK`, `INT_ACK`, and
`INT_FORCE`. A level-sensitive device is ultimately acknowledged at the device;
clearing only the controller bit while the device still asserts its request must
cause the interrupt to remain pending. `INT_FORCE` is important because it lets
software validate vectors and register preservation without external hardware.

## 65C02 Plan

### Native mechanism

- `/IRQ` is one maskable, active-low, level-sensitive input.
- `/NMI` is an active-low edge-triggered nonmaskable input.
- `$FFFA-$FFFB`: NMI vector.
- `$FFFC-$FFFD`: reset vector.
- `$FFFE-$FFFF`: shared IRQ/BRK vector.
- The CPU automatically stacks PC and status. The handler must preserve every
  additional register it changes.

### Recommended allocation

- `/IRQ`: combined UART, timer, ATtiny, VERA, RTC, and expansion requests.
- `/NMI`: watchdog or unrecoverable hardware event only. Do not use NMI for
  UART, VERA, input, RTC, or a normal timer.

### Individual 65C02 PCB wiring

For the manufactured board, add a small interrupt-combiner daughterboard or use
available programmable-logic inputs rather than cutting several peripheral
outputs together. Wire it as follows:

```text
16550 IRQ ----------------------> combiner/CPLD UART_IRQ
ATtiny ADAPT_READY --+----------> combiner/CPLD ADAPT_READY
                     +----------> existing 8255 PC1
VERA IRQ -> level translator ---> combiner/CPLD VERA_IRQ
optional timer/RTC -------------> combiner/CPLD dedicated inputs
combiner active-low output ------> W65C02S /IRQ
10k pull-up: /IRQ to +5V
W65C02S /NMI --------------------> 10k pull-up; watchdog header/test pad only
```

The logical equation is `/IRQ = NOT(UART_IRQ OR ADAPT_READY OR VERA_IRQ OR
TIMER_IRQ OR RTC_IRQ)` after every source is normalized to active high inside
the logic. A GAL/CPLD implementation should also supply mask, pending, and force
bits. A simple cascaded OR plus inverter is acceptable for a first one-source
test but provides no masks or software forcing.

On the next standalone 65C02 PCB revision, route all raw requests to the main
GAL/CPLD, its `/IRQ` output to the CPU, and both `/IRQ` and `/NMI` to labeled test
pads. No interrupt-acknowledge bus wiring is required for the 65C02.

### Required JRE8BOS work

1. Reserve stable resident RAM for IRQ/NMI assembly entry stubs.
2. Install `$FFFA-$FFFF` after ROM reclaim and before enabling any source.
3. Keep reset behavior safe: hardware reset restores ROM before the reset vector
   is fetched.
4. Distinguish BRK from hardware IRQ in the common vector.
5. Save and restore A, X, and Y in the assembly front end.
6. Preserve the current memory-bank/MMU state. An interrupt may arrive while an
   app has a bank window mapped; the ISR must either use only fixed RAM/I/O or
   atomically select and restore a known mapping.
7. Initialize and clear devices first, then enable their interrupt bits, and
   execute `CLI` last.

### Limitations

- All maskable devices share one hardware vector unless an external controller
  supplies status that the ISR can inspect.
- The hardware stack is only 256 bytes and is shared with normal subroutine
  activity. Nested interrupts and C ISR calls are risky.
- cc65 uses a software C stack and zero-page runtime state. The first ISR should
  be assembly-only and call C only through an explicitly interrupt-safe wrapper.
- NMI can interrupt bank-switch critical sections and therefore must not depend
  on normal banked services.
- `WAI` is useful for idle once IRQ is reliable, but it must not be introduced
  before every wake source and vector has been tested.

## Z80 Plan

### Native mechanism

- `/INT` is the maskable active-low request.
- `/NMI` is falling-edge triggered and vectors to `$0066`.
- IM 0 executes an instruction supplied during acknowledge and is the reset
  default; it is not recommended here.
- IM 1 vectors every maskable interrupt to `$0038`.
- IM 2 combines the `I` register with a controller-supplied vector byte and
  reads a two-byte handler address from a memory table.

### Recommended first implementation

Use IM 1 with a shared `/INT` line and a resident dispatcher at `$0038`. This
requires no device to drive the data bus during interrupt acknowledge. Keep the
NMI stub at `$0066` reserved for fatal/debug use.

Move to IM 2 only when a CPLD or Z80-compatible daisy-chain controller can
provide a deterministic vector byte during `M1_N + IORQ_N` interrupt
acknowledge. A 16550 does not provide a Z80 IM 2 vector by itself.

### Individual Z80 PCB wiring

Use the same separate-input combiner approach as the 65C02, but drive the Z80's
active-low `/INT` input:

```text
16550 IRQ ----------------------> combiner/CPLD UART_IRQ
ATtiny ADAPT_READY --+----------> combiner/CPLD ADAPT_READY
                     +----------> existing 8255 sense input
VERA IRQ -> level translator ---> combiner/CPLD VERA_IRQ
optional timer/RTC -------------> combiner/CPLD dedicated inputs
combiner active-low output ------> Z80 /INT
10k pull-up: /INT to +5V
Z80 /NMI ------------------------> 10k pull-up; watchdog header/test pad only
```

The manufactured-board retrofit may use a daughterboard connected at the CPU
and peripheral test points. The next standalone PCB should route the sources
through its ATF1504AS (or a larger replacement) and reserve `M1_N`, `IORQ_N`,
`RD_N`, and D0-D7 at that logic. IM 1 needs only `/INT`; reserving the other nets
allows a later IM 2 acknowledge cycle and vector byte without another PCB
revision. Do not let the CPLD drive D0-D7 during IM 1 interrupt acknowledge.

### Required JRE8BOS work

1. Install stable RAM stubs at `$0038` and `$0066`, or arrange fixed jumps from
   those locations to resident high memory.
2. Select IM 1 (or the later IM 2 table) explicitly before `EI`.
3. Save all main and index registers used by the handler. Do not assume the
   alternate AF/BC/DE/HL set is unused without making that an ABI rule.
4. Preserve and restore the ATF1504AS bank mapping.
5. Use `RETI` for maskable handlers so future daisy-chain hardware can observe
   end-of-interrupt; use `RETN` for NMI.
6. Remember that `EI` takes effect after the following instruction, normally
   making `EI` followed immediately by `RETI` the safe exit sequence when
   re-enabling interrupts.

### Limitations

- IM 1 provides no source identity; software must poll status registers.
- IM 2 needs a vector source and a correctly aligned/initialized table. Floating
  data during acknowledge can select an arbitrary entry.
- Traditional Z80 daisy chaining imposes physical priority order and requires
  compatible peripherals. The current 16550/8255/VERA mix is not such a chain.
- The current resident system deliberately runs with interrupts disabled.

## MC68B09P Plan

### Native mechanism

- `/IRQ` is the normal maskable level request and stacks the complete machine
  state.
- `/FIRQ` has higher priority and stacks only CC and PC for lower latency.
- `/NMI` is edge-triggered and cannot be masked. It is not recognized until the
  system stack pointer has first been loaded.
- Vectors are `$FFF6` FIRQ, `$FFF8` IRQ, and `$FFFC` NMI.

### Recommended allocation

- `/IRQ`: shared UART, ATtiny, VERA, RTC, and expansion dispatcher.
- `/FIRQ`: system timer, or a very small UART-byte capture routine if measured
  latency requires it.
- `/NMI`: watchdog/fatal hardware only.

FIRQ is beneficial only when its handler uses very few registers. If it saves
the full machine state or calls ordinary C, its speed advantage largely
disappears.

### Individual MC68B09P PCB wiring

Keep the existing 10 kOhm pull-ups on `/IRQ`, `/FIRQ`, and `/NMI`. Route raw
requests separately to the board decoder CPLD/GAL:

```text
UART IRQ, ATtiny READY, VERA IRQ,
RTC/expansion -> CPLD inputs -> combined active-low output -> CPU /IRQ
timer output  -> CPLD mask/force logic -> active-low output -> CPU /FIRQ
watchdog only ---------------------------------------------> CPU /NMI
```

Retain a solder-jumper option to route UART IRQ to `/FIRQ` for latency
experiments, but populate the `/IRQ` route by default. Put test pads on all
three CPU interrupt pins. The CPU has fixed vectors, so no interrupt-acknowledge
or vector-data wiring is needed. If the first board has insufficient logic,
populate only UART-to-`/IRQ` and keep the remaining source footprints isolated.

### Required JRE8BOS work and limitations

- The ROM-overlay transition must leave valid RAM vectors before interrupts are
  enabled.
- A FIRQ routine must explicitly save every register it uses beyond the
  automatically stacked CC and PC.
- IRQ and FIRQ are level requests; clear the device before `RTI` or the CPU will
  immediately enter again.
- Use `SYNC`/`CWAI` for idle only after stack, masks, and wake sources are proven.
- Keep NMI independent of banked memory. If optional `$4000-$7FFF` banking is
  fitted, normal handlers must preserve its page register.

## 8088 and 8086 Plan

### Native mechanism

- `INTR` is a maskable active-high level request controlled by the FLAGS `IF`
  bit.
- `NMI` is rising-edge triggered and invokes interrupt type 2.
- The CPU performs two interrupt-acknowledge cycles for `INTR`; external
  hardware supplies an 8-bit interrupt type.
- The interrupt vector table occupies physical `$00000-$003FF`, with four bytes
  per type (`IP`, then `CS`).

### Recommended controller

Use an 8259A-compatible PIC or a CPLD implementing the same essential behavior.
It supplies eight request inputs, masking, fixed/rotating priority, the vector
type during acknowledge, and explicit end-of-interrupt handling. Directly
combining devices onto `INTR` still leaves no safe vector byte source.

Suggested initial PIC inputs:

| PIC input | Source |
|---:|---|
| IR0 | system timer |
| IR1 | ATtiny adapter |
| IR2 | VERA |
| IR3 | 16550 UART |
| IR4 | RTC alarm/MFP |
| IR5-IR7 | expansion |

The exact order may be changed, but it must be identical in hardware and the
OS. Reserve NMI for watchdog/fatal events.

### 8088 versus 8086 wiring

The interrupt architecture is otherwise the same. The 8088 PIC uses the normal
8-bit data bus. On an 8086, place an 8-bit PIC on D0-D7 and map it at even I/O
addresses; CPU A1 becomes the PIC's register-select bit while A0/`BHE_N` select
the low byte lane. Alternatively use a 16-bit-aware bridge in the CPLD.

### Individual 8088/8086 PCB wiring

Fit one 8259A-compatible PIC or equivalent CPLD on each standalone CPU board;
do not depend on a backplane card to create the interrupt type. For a physical
8259A in single-controller mode:

```text
8259 INT        -> CPU INTR
CPU /INTA       -> 8259 /INTA
CPU /RD, /WR    -> 8259 /RD, /WR
reset           -> 8259 RESET
decoded PIC CS  -> 8259 /CS
8259 IR0-IR7    <- individually normalized peripheral requests
8259 D0-D7      <-> CPU low data byte
8259 SP/EN      -> single/master setting required by the fitted variant
8259 CAS0-CAS2  -> test pads; unused for a single PIC
CPU NMI         <- 10k pulldown plus watchdog/fatal pulse source only
```

On the 8088, connect CPU A0 to the PIC A0 register-select input. On the 8086,
place the PIC on D0-D7 at even I/O addresses, connect latched CPU A1 to PIC A0,
and include the low-byte-lane condition in `/CS`. Route the CPU's interrupt-
acknowledge signal explicitly even if a CPLD implements the PIC; normal I/O read
cycles are not a substitute for the two acknowledge cycles. Put test pads on
every IR input, `INT`, `INTR`, and `/INTA`.

Normalize the current active-high UART IRQ and ATtiny `READY` as required by the
chosen PIC mode. Level-shift VERA IRQ before it reaches 5 V logic. The PIC input
mode, polarity-conversion logic, and software initialization must agree.

### Required JRE8BOS work and limitations

- Keep the IVT writable and stable after the boot overlay changes.
- Install vectors before enabling the PIC or executing `STI`.
- Each ISR must preserve the registers and segment registers it uses, clear the
  device, send the required PIC EOI, and return with `IRET`.
- Hardware interrupt entry clears IF and TF. `STI` has a one-instruction delay;
  use that behavior deliberately rather than depending on accidental timing.
- Establish a valid SS:SP before any interrupt can occur. Stack-segment updates
  require the documented safe instruction sequence.
- Do not assume IBM-PC IRQ numbers, BIOS services, or DOS vector ownership;
  JRE8BOS may use DOS-like commands without becoming PC-compatible hardware.
- NMI cannot be masked by CLI and must never depend on an uninitialized segment
  register or foreground-owned buffer.

## 68000 Plan

### Native mechanism

- `/IPL2-/IPL0` encode interrupt levels 1 through 7; `111` means none and `000`
  means level 7.
- The status register contains a three-bit interrupt mask. A request above the
  current mask is accepted.
- During interrupt acknowledge, hardware can provide a vector number or request
  the level's autovector using `/VPA`.
- Autovectors are vector 25 through 31 for levels 1 through 7. Each vector entry
  is a 32-bit address in the table beginning at address zero.
- Level 7 should be treated as NMI/emergency service, not a routine peripheral
  level.

### Recommended first implementation

Use CPLD-generated autovectors. Encode each active backplane IRQ into a native
level and assert `/VPA` only during the matching interrupt-acknowledge cycle.
This avoids driving a vector byte on the 16-bit data bus. If several devices
share one level, its handler polls their status in fixed priority order.

Suggested mapping:

| 68000 level | Source |
|---:|---|
| 1 | expansion/RTC |
| 2 | ATtiny adapter |
| 3 | VERA |
| 4 | UART |
| 5 | system timer |
| 6 | reserved high-priority device |
| 7 | watchdog/fatal event |

### Individual 68000 PCB wiring

The standalone 68000 board needs a local CPLD priority encoder and autovector
generator. Reserve these connections in the first PCB layout:

```text
UART/ATtiny/VERA/timer/RTC requests -> separate CPLD inputs
CPLD IPL2-IPL0 outputs              -> CPU /IPL2-/IPL0
CPU FC2-FC0 and /AS                 -> CPLD acknowledge-cycle detector
CPLD /VPA                           -> CPU /VPA
CPU /VMA and E                      -> test pads for autovector timing debug
CPLD /DTACK                         -> CPU /DTACK for normal bus cycles only
```

The CPLD encodes the highest pending enabled source as the level in the table
above. During a CPU-space interrupt-acknowledge cycle for that level, it asserts
`/VPA` to request the corresponding autovector. It must not assert `/DTACK` for
the same acknowledge cycle. Keep `/IPL2-/IPL0` pulled high with 10 kOhm so an
unprogrammed CPLD means no interrupt.

Level 7 should have its own watchdog/fatal input rather than sharing the routine
peripheral encoder. Put test pads on each raw request, all three IPL outputs,
`FC2-FC0`, `/AS`, `/VPA`, and `/DTACK`. VERA IRQ must pass through the same
3.3 V/5 V-safe input translation used for its other host-facing outputs.

### Required JRE8BOS work and limitations

- The original 68000 has no vector-base register. The vector table must remain
  visible at address zero after the boot ROM overlay is removed, matching the
  RAM-vector copy plan in the 68000 bring-up document.
- Install a valid supervisor stack before lowering the interrupt mask.
- Save every D/A register used, acknowledge the device, and return with `RTE`.
- The encoded IPL inputs require a real priority encoder; simply OR-ing request
  lines together does not produce a valid level.
- `/VPA`/autovector timing is part of the asynchronous bus protocol and must be
  generated only for interrupt acknowledge, not for ordinary I/O cycles.
- A vectored controller can later provide distinct vectors, but must drive the
  correct byte lane and terminate the acknowledge cycle correctly.
- Bus error, address error, illegal instruction, and other exceptions share the
  same table but are not peripheral interrupts. Give them diagnostic handlers
  before enabling routine IRQs.

## Software Architecture

### Resident ownership

The resident OS owns CPU vectors and hardware interrupt enables. Transient apps
must not replace vectors, reprogram the interrupt controller globally, or clear
events belonging to another subsystem. Apps receive queued input and timing
events through portable OS services.

Platform assembly entry stubs should call a common semantic dispatcher where
practical, but the binary frame and return instruction remain CPU-specific.

### ISR rules

Every handler must:

1. Preserve the documented register set and active bank mapping.
2. Identify the source without destructive reads of unrelated devices.
3. Move only bounded data into a resident queue or update a counter/flag.
4. Clear the device's interrupt condition.
5. Acknowledge the external controller when applicable.
6. Restore mapping/registers and use the CPU's interrupt return instruction.

Never wait indefinitely inside an ISR. Ring-buffer overflow should increment a
drop counter and discard according to a documented policy rather than blocking.

### Critical sections

Provide platform functions equivalent to `irq_save_disable()` and
`irq_restore(previous_state)`. They must preserve the caller's prior mask state,
not blindly enable interrupts on exit. Use them around queue indices, bank
register transitions, and vector/controller updates. NMI/fatal handlers require
separate reasoning because normal mask functions cannot exclude them.

### Initialization order

For every platform:

1. Enter with maskable interrupts disabled.
2. Establish valid CPU and C stacks.
3. Complete ROM/RAM overlay transitions.
4. Install exception and interrupt vectors in stable memory.
5. Initialize resident queues and counters.
6. Disable and clear all device interrupt sources.
7. Initialize the controller, polarity, priority, and masks.
8. Enable selected device sources.
9. Clear any event that arrived during setup.
10. Enable CPU interrupts last.

Shutdown or reboot performs the reverse: mask CPU interrupts, disable devices,
then change memory mappings.

## Recommended Implementation Sequence

1. Add `INT_FORCE` or an equivalent software interrupt diagnostic and prove
   vector entry/return with no peripherals enabled.
2. Add UART RX buffering on one current platform.
3. Add ATtiny `READY` and prove keyboard/SNES/mouse queues under load.
4. Port the same semantic dispatcher to the other current platform.
5. Add a low-rate timer and monotonic tick only if an OS feature needs it.
6. Add VERA vertical-blank events for games.
7. Carry the abstraction into MC68B09P, then 8088, 8086, and 68000 ports.
8. Consider CPU idle instructions only after all required wake paths work.

The first hardware experiment should be on a current board with one source,
not simultaneous UART, input, timer, and video interrupts.

## Validation Checklist

- Trigger each source independently and verify its count.
- Force simultaneous sources and verify documented priority and no starvation.
- Leave a level source asserted and verify the handler does not return into an
  uncontrolled interrupt loop.
- Generate an interrupt during a banked-memory operation and verify mapping is
  restored.
- Fill each ring buffer and verify bounded overflow behavior.
- Trigger events while a transient app runs and while the shell is idle.
- Verify NMI/fatal handling with maskable interrupts disabled.
- Verify reboot/reset restores ROM vectors and disables peripheral requests.
- Measure maximum ISR time and stack usage on every CPU.
- Run FAT/SD writes under interrupt load and confirm ISRs never touch their
  non-reentrant state.

## References

- [WDC W65C02S data sheet](https://www.wdc65xx.com/wdc/documentation/w65c02s.pdf): IRQ/NMI behavior and vector locations.
- [WDC W65C22S data sheet](https://www.wdc65xx.com/wdc/documentation/w65c22.pdf): VIA timers, interrupt flags, and enables.
- [Zilog Z80 CPU User Manual](https://www.zilog.com/docs/z80/um0080.pdf): IM 0/1/2, NMI, acknowledge timing, `RETI`, and `RETN`.
- [Motorola MC6809 data sheet](https://www.bitsavers.org/components/motorola/_dataSheets/6809.pdf): IRQ, FIRQ, NMI, stacking, and vector map.
- [Intel 8086 Family User's Manual](https://www.inf.pucrs.br/~calazans/undergrad/orgcomp_EC/mat_microproc/intel-8086_family_Users_Manual.pdf): INTR/NMI processing, acknowledge cycles, IVT, and stack behavior.
- [Motorola M68000 Family Reference](https://bitsavers.trailing-edge.com/components/motorola/68000/M68000_Family_Reference_1988.pdf): interrupt levels, acknowledge cycles, autovectors, and exception vectors.

