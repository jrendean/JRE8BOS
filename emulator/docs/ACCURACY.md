# Accuracy matrix

Initial checkpoint: 2026-11-23. No component has verified bus-cycle timing.

Installed-target update, 2026-12-23: matching complete 6502 flash captures now
identify the R48.156.1 binary; the user directs us to assume the same image on
Z80, whose captured prefix matches. The old rev4 model is not thereby verified
against that image. Exact source revision, banked registers/FX and physical
timing remain separate. [Target, assumption and next comparison](WORK_STATUS.md#installed-vera-target-follow-up-2026-12-23).

Installed-target update, 2026-12-23: matching complete 6502 flash captures now
identify the R48.156.1 binary; the user directs us to assume the same image on
Z80, whose captured prefix matches. The old rev4 model is not thereby verified
against that image. Exact source revision, banked registers/FX and physical
timing remain separate. [Target, assumption and next comparison](WORK_STATUS.md#installed-vera-target-follow-up-2026-12-23).

## Existing-system acceptance, 2026-12-22

Feature work resumed by explicit user instruction on 2026-12-11. This section
supersedes the historical pause and functional gaps below only for the scoped
features listed here. [WORK_STATUS](WORK_STATUS.md) owns current acceptance
and evidence paths. No physical timing or installed-VERA compatibility claim
is added. Both boards run at the user-confirmed 10 MHz; the Z80 is Z84C0010PEG,
and the LCD is LCM2004E, 20x4 HD44780-compatible.

| Area | Accepted functional behavior | Remaining boundary |
| --- | --- | --- |
| LCD | Display/entry shifting, DDRAM/CGRAM address wrap, latched data reads with stepping, 5x10 custom glyph presentation; bus and pixel fixtures | Representative ASCII only; installed CGROM, oscillator, electrical reset and invalid-command/busy edge cases lack physical validation |
| MCP7940N | Register masks, coherent burst reads, alarm matching/MFP, signed fine/coarse trim, explicit battery/main-power transitions and power-fail timestamps | Nominal integer-ns model; no oscillator startup/analog model, trimmed MFP phase validation or separate RTC persistence file; MFP is not connected to CPU IRQ |
| SD | Persistent overlays, atomic save and retained state on failed load, CMD18/CMD12, SDSC addressing, initialized register reads, CMD27 CSD programming/protection, CMD32/33/38 erase, power-loss and rejected-command fixtures | Synthetic small-card capacity; no password/native-SD/UHS/SDIO/vendor modes; nominal busy; card registers require snapshots for persistence across reopening |
| VERA | Pinned rev4 clocked layer/sprite/VRAM arbitration and double-buffered VGA composition checked against 22,400 RTL clocks; retained DATA prefetch and delayed writes; PSG/PCM/BRAM/FIFO/DAC checked against 4096 RTL clocks | Board CDC phase, composite/interlace, FX, physical I2S/analog timing and installed bitstream identity remain open |
| Input adapter | Default packet model plus optional scheduled ATtiny861A firmware with digital PS/2/SNES/PPI; both backends have guest fixtures | Additional MCU peripherals, physical firmware identity and electrical timing remain open |
| State/debug/replay | Versioned explicit little-endian CPU/device/host-input/SD snapshots, pending transactions, inspectable faults, side-effect-free peeks, break/watch/step scripts, virtual-tick input recording/replay with initial-state identity; final state/frame and run-window audio manifests | Built-in CPU scheduler only; external events/interrupt-ack callbacks unsupported; terminal/settings/speaker queue excluded; no full independent CPU conformance |
| Desktop | Correct INI flush handling; dynamic DIR smoke checks; storage save/load/discard, snapshots/step/recording, audio reconnect, terminal/scrollback and configurable controller bindings | Physical gamepad/speaker and device recovery validation remain open |

Native MSVC passes 23 CTest cases. GCC and Clang under WSL pass 25 cases,
including both offline vector gates. The full supplied WDC corpus passed all
2,540,000 cases. The Z80 corpus passed all 1,604,000 cases; twelve physical
SCF/CCF results also match. See [VECTOR_TESTS](VECTOR_TESTS.md) for the comparison
scope and physical limits. Both existing guests have shell, DIR, DATE, BANK VERIFY
and base-image preservation checks. SIEVE timing and CRC32 file identities match
both physical boards; electrical timing verification stays pending.

## Historical checkpoints

Device protocol update, 2026-12-22: RTC MFP uses running divider phase and
trim/bypass policy; SD CMD12 preserves simultaneous outgoing block data. CRC
rejection/retry and LCD busy/read fixtures pass with all 18 local tests and
both-guest boot/diagnostics. Evidence: `output/logs/emulator-finish/device-*`.
These corrections do not establish physical oscillator or bus timing parity.

Host bindings update, 2026-12-22: [INPUT_BINDINGS](INPUT_BINDINGS.md) adds
per-CPU keyboard and XInput mapping, validation and held-input cleanup. All
18 local MSVC/GCC/Clang tests and both-guest desktop smoke pass. Actual AVR,
PS/2 electrical behavior and physical controller validation remain open.

Host terminal update, 2026-12-22: [TERMINAL](TERMINAL.md) records the portable
bounded screen/history/parser and native desktop integration. All 17 local
MSVC/GCC/Clang tests, sanitizer checks and both-guest desktop smoke pass. This
changes host presentation only; terminal state remains outside device snapshots.

Branch/control/bit update, 2026-12-22: the independent CPU fixtures now cover
6,137,301 bounded cases and all 16 local MSVC/GCC/Clang tests pass. Stack,
relative/control and bit results are detailed in [CPU_CONFORMANCE](CPU_CONFORMANCE.md).
No production CPU timing changed; physical captures remain pending by user
direction, and full instruction/installed-variant parity is still unverified.

Addressing/word/prefix/rotate update, 2026-12-22:
[CPU_CONFORMANCE](CPU_CONFORMANCE.md) records 603,861 additional independent
result/flag/address/preservation cases, for 1,954,581 bounded CPU vectors total.
All 15 local MSVC/GCC/Clang tests pass. These are flat-bus adapter fixtures;
they do not establish full board decode, instruction-cycle or physical timing
conformance. No production CPU or timing implementation changed.

Arithmetic update, 2026-12-22: [CPU_CONFORMANCE](CPU_CONFORMANCE.md) supplies
1,350,720 independent arithmetic vectors through the public adapters. Native
MSVC and Linux GCC/Clang pass the bounded result/flag checks; no production
CPU timing or device behavior changed. Full addressing/opcode and physical
timing conformance remain open.

Delivery update, 2026-12-22: [DELIVERY](DELIVERY.md) adds the Windows x64 runtime
ZIP, retained notices and extracted-runtime acceptance. Portable Linux GCC and
Clang CMake builds each pass 13 tests, including independent CLI overlay/replay
format fixtures. CI is configured for those compilers and Windows MSVC; hosted
execution has not been observed. These checks establish delivery/functional
behavior, not additional physical timing accuracy.

2026-11-29 documentation review: ongoing guest performance/memory work may
supply new hardware timing/I/O/bus-trace comparisons. Record the exact CPU,
clock, binaries, storage layout and inputs for each comparison. An optimization
or emulated cycle count alone does not raise a component's accuracy status.
Keep previous workloads as regressions and record model discrepancies explicitly.
Feature development remains paused; see [PAUSED.md](PAUSED.md) and the guest
[performance workstream](../../docs/NEXT_WORK.md#standing-performance-memory-and-code-size-workstream).
Board-source revisions below are file-header revisions; upstream CPU hashes
are recorded separately.
The pinned W65C02S and Z80 cores are recorded in [third-party provenance](../third_party/chips/README.md).
The user confirms both physical CPUs run at 10 MHz; the desktop defaults to
that frequency for both profiles. Exact part identity and measured clock-domain
relationships still need a hardware inventory. Tests do not establish board parity.

VERA module-specific source baseline: the user identified `jburks/vera-module`;
its default `rev4-clean` commit `65bd5378df14f63354c74bbf189820299debd834`
has matching FPGA-source/doc blob IDs to the original rev4 reference (101 files).
The SPI register bits match the current emulator. This identifies a source
baseline, not the flashed bitstream. See [SPI review](../../docs/hardware/VERA_SPI_REVIEW.md)
for hashes, branch distinctions and remaining physical-module identification.
The user also confirmed purchase from Wavicle's Tindie VERA listing. Supplemental
seller advertising includes X16-enhanced features, so default-branch source
identity is not firmware identity. Use `UTILS\VERA PSG STATUS` on the real
system to capture supported version bytes; see the
[purchase/hardware notes](../../docs/wiring/complete/VERA_WIRING_PLAN.md).

Hardware report 2026-11-28: `56 30 9C 01` (numeric version tuple 48/156/1).
The exact build is unconfirmed; repeatability and both-CPU comparison remain
open. This is evidence beyond the old source baseline, not permission to
resume emulator feature work or relabel its rev4 model as matching hardware.

Validation at this checkpoint: `emulator/build.ps1 -Test` passed natively on
Windows using Visual Studio 2026 Professional, MSVC 19.51.36260.0 (x64), and
Windows SDK 10.0.26100.0, with C11 and configured warnings treated as errors.
The script discovers and initializes Visual Studio from normal PowerShell.
`sh emulator/build.sh` also passed under Ubuntu/WSL with the installed `cc`.
Both profile checks, invalid-profile rejection, board/MMU, CPU/runtime and device
regressions passed. Runtime tests include rational clocks, deterministic event
ordering, reset/vector reads, CMOS RMW/page-cross/bit-branch sequences, valid BCD,
IRQ/NMI, WAI/STP, ROM length/error handling and CSV formatting. Full upstream
opcode suites have not been run locally. There is no hardware trace evidence.
All eleven native Windows CTest cases pass; the portable unit tests pass with GCC under
Ubuntu/WSL. UART/device fixtures cover framing deadlines, FIFO/IRQ/timeout/overrun,
loopback, VERA ports/SPI, SD CRC and
volatile overlays, RTC I2C/rollover and adapter transport. Real-guest smoke tests
boot unmodified ROM/stage/system, run DIR/DATE/BANK VERIFY, compare two generated
images and confirm the base image remains unchanged. Earlier cross-host startup
traces matched before peripheral bring-up; no new cross-host parity claim yet.
No guest source was changed or guest build required.

| Component | Functional state | Timing implemented / verified | Evidence and gaps |
| --- | --- | --- | --- |
| W65C02S CPU | Pinned cycle-stepped core, adapter, targeted local fixtures | Whole-cycle sequencing only / no hardware verification | See `CPU_SELECTION.md` and `tests/test_runtime.c`. Full independent opcode suites, PHI2 phases, extra pins, physical reset and RDY/write fidelity remain open. |
| 65C02 board decode | CPU-driven memory transactions and direct fixtures | No physical phases / no | `6502Decoder.PLD` rev 02; `tests/test_machine.c`. MMIO page, reset ROM, reclaim, slot decode; no PHI2/OE/WE phases, device-register aliases, waits, or open-bus voltage model. |
| Z80 CPU/board decode | Pinned T-state core, memory/I/O adapter, real SD boot | T-state access strobes / no hardware verification | `Z80Decoder.PLD` rev 05; `tests/test_z80.c` covers prefixes/LDIR/DAA, high-byte I/O aliases, WAIT/HALT, M1/refresh, reset and IM0/1/2/EI/NMI. Acknowledge uses a separate callback; no accidental MMU writes. Full opcode suites, exact CPU variant/clock, physical bus phases, RESET and BUSREQ/BUSACK remain open. |
| Common MMU/SRAM | Completed selected writes and physical address translation | No / no | `JRE8MMU.PLD` rev 10; all 32 banks, aliases, boundaries, set-only ROM disable, reset tested. No selected-write clock edges or propagation timing. RAM contents on power-up are a deterministic test policy. |
| ROM/SD boot | Exact-size loader and unmodified ROM/STAGE0/SYSTEM reach shell | Functional loader path / no hardware verification | FAT is read by guest over SPI, not intercepted. DIR, DATE and BANK VERIFY run from staged image. Runtime artifact-hash manifest remains open. |
| Virtual time | Rational-period clocks and deadline scheduler; CSV CPU bus traces | CPU cycles with nanosecond resolution / no hardware verification | Explicit frequency, deterministic deadline/priority/registration ordering; checked overflow/stale times. No device clock domains, physical half phases or measured clock ratios yet. |
| 16550 UART | DLAB, FIFOs, IIR/IER/LSR/MSR/SCR, modem loopback, host RX/TX | Rational frame deadlines / no physical validation | Configurable 1.8432 MHz default is unconfirmed. FIFO threshold/timeout, THRE/TEMT, overrun, modem deltas and inspection tested. No physical serial-bit sampling/parity detection, BREAK waveform, DMA or variant-specific THRE delay. BREAK requests stop explicitly. Default board IRQ disconnected. |
| 8255/LCD/LEDs | Mode 0/directions/BSR, two PPIs, initial LCD DDRAM/CGRAM/nibbles and UART MCR LEDs; HD44780-style dot display, display-off, cursor/blink | Initial LCD busy deadlines; blink uses virtual time and a nominal 270 kHz oscillator / no physical validation | PPI modes 1/2 reject explicitly. LCD view follows guest 20x4 offsets, uses representative printable ASCII and CGRAM pixels; extended CGROM is unresolved except filled 0xFF. Display shifting, full read-data behavior, 5x10 mode, installed geometry/CGROM variant, oscillator phase, floating-bus policy and reset domains need more validation. |
| VERA video/audio/SPI | Register/VRAM ports; snapshot graphics; PSG/PCM; headless VGA VSYNC/LINE/AFLOW/collision status; SPI/SD boot | 25MHz VGA line/blank timeline, registered LINE status; audio 25MHz/512; provisional SPI / no physical validation | Polling PSG frame tests pass with IEN zero. W1C low 3 bits, live AFLOW below 1024 bytes, 4095-byte FIFO capacity, composer scanline readback and rev4 reserved CTRL bits tested. Higher-Z sprite priority/equal-Z index priority and masked pixel collisions follow pinned RTL. No physical VRAM fetch arbitration, 798-clock sprite budget, pixel-level effects, exact audio pipeline/noise phase or reset/reconfiguration model. Composite/interlace writes reject; current-field/FX/installed version remain gaps. |
| SD | SDv2/SDHC-style initialization, R1/R3/R7, CSD/CID, single reads/writes, multi-write framing, CRC, FAT image builder, volatile overlays | SPI deadlines and provisional 250 us programming busy / no physical validation | 512-byte sectors, images <=32 MiB, virtual capacity is a development profile. Multi-block reads, SDSC, command coverage, power/error injection, real capacity constraints and persistent overlays remain open. No X16 SD code imported. |
| MCP7940N/I2C | Open-drain 8255/74LS07 lines, address/ACK/pointers/SRAM, BCD calendar, leap rollover, oscillator start/stop | Virtual second progression / no physical validation | DATE works through real guest I2C code. Initial calendar 2000-01-01; CPU reset preserves it. Alarm/calibration effects, MFP, coherent read latching, full register masks, battery/power-fail domains and persistence remain open. |
| ATtiny/PS2/SNES | Host packet tier, US set-2 translation, relative mouse, four SNES states; focused Win32 input | Logical pin edges; host gamepad poll about 33ms / no firmware timing | Desktop keyboard DIR works on both guests through GPIO. Packet translation/overflow/backpressure/focus releases tested. Four XInput slots and one selectable keyboard controller port; no physical hotplug test or custom bindings yet. Actual PS/2 wires, AVR execution, firmware timing/debounce/timeout and extended keyboard coverage remain open. |
| IRQ/reset domains | Current physical profiles have no interrupt wires; device flags still run | Explicitly connected test fixtures only / no physical validation | User confirms no hardware interrupts wired. UART/VERA routing defaults false. Tests deliberately connect VERA to exercise 65C02 IRQ/WAI and Z80 IM1/acknowledge/clear; shipped profiles remain polling-only. Physical reset/half phases and battery/SD/VERA reset domains remain gaps. |
| Desktop/replay/snapshots | Native Win32 desktop, optional serial, panel, focused input and WinMM speakers | Buffered paints, 5Hz changed-only live panel; independent worker / no physical validation | Both boards pass paint, serial/adapter DIR, settings switching and refresh fixtures. Timer invalidation excludes settings controls; paused unchanged panels do not repaint. Hidden/minimized views skip timer paints. Host audio resamples to 48kHz with bounded queue; mute/turbo preserve device state. Physical sound/gamepad checks, full terminal/scrollback, device recovery, recording and complete snapshots remain open. |
| Future CPU boards | Unimplemented | No / no | 6809, 8088, 8086, 68000 require defined board profiles and equivalent gates. |

## Historical startup checkpoint before peripheral implementation

Input: `output/rom/6502/rom_burn.bin`, 32,768 bytes; SHA-256
`33c1d86c1732b949853ae6579bc170b7abfeb6ce50b0bc75cff8ef2aa19bb970`
(measured with the host hash tool; runtime hashing is not implemented yet).
At an explicitly configured 1 MHz, execution reads reset vector `$8029`, runs
startup and reaches a write of `$80` to `$FE23` (UART LCR) at cycle 20,737,
virtual time 20,737,000 ns, PC `$C66F`. It stops with `unimplemented`, as required.
No guest image was patched. This demonstrates ROM startup execution, not
successful serial/SD boot or physical-board accuracy. Captures are generated
under `output/emulator/posix/`; the ROM may change after future guest builds.
Two runs produced identical CSV bytes (SHA-256
`bd128fca151c6f73d0f9fa3ad7503788af96c21dc1e26a48683782b4deb41b16`).
Native Windows traces under `output/emulator/msvc/` reproduce those events;
their text-mode CRLF line endings differ from the POSIX capture's LF bytes.

## SD-to-shell checkpoint

| Staged artifact | SHA-256 |
| --- | --- |
| `STAGE0.BIN` | `b7c382dd1bed132cd22256a3cb847fdded93a062e4a0638b9bce67816312a412` |
| `SYSTEM.BIN` | `d30f776690dd86c9248905384776ac086eafd886edceb2515ccac636f558a27c` |

The same ROM plus the existing staged `STAGE0.BIN` and 31,266-byte `SYSTEM.BIN`
boot at a configured 1 MHz using a generated 16 MiB FAT16 image. The shell
appears within the 50-million-cycle run; 148 sectors have been read. `smoke_boot.ps1`
also runs DIR, DATE (initial calendar 2000-01-01) and BANK VERIFY (app banks
08-1F). Its artifacts include serial captures and two byte-identical disk images
under `output/emulator/smoke/<run-id>/`. The read-only base hash is unchanged.
This proves a functional software path, not full board/device accuracy.

## Z80 SD-to-shell checkpoint

| Z80 staged artifact | SHA-256 |
| --- | --- |
| `rom_burn.bin` (32,768 bytes) | `086ead72f433285c99bebd052238b3764ee0e77ae7f10cf8c1f5ea2b9cf58c96` |
| `STAGE0.BIN` | `89628b48e03e650c0a0c4ce9260786fb390c648cb7a311e0e2a828c3e862aa00` |
| `SYSTEM.BIN` (25,915 bytes) | `e8ec24ab0c4ac6ccae116b334c979cc898dc12d2d95ef74f9a6b143da70e9bab` |

At a configured 4 MHz, unmodified Z80 boot loads SYSTEM at 8400 and reaches
`A:\>` within 100 million T-states. `smoke_boot.ps1 -Machine all` passes shell,
DIR, DATE and BANK VERIFY (08-1F) on both boards. The Z80 cases run 160 million
T-states with input at 20 virtual seconds; the 65C02 uses 80 million cycles and
input at 40 seconds. Both deterministic-image and base-preservation checks pass.
Native captures are under `output/emulator/smoke/d5ac489f48b74ec993ca692160ed8458/`.
These are configured simulation clocks, not measured installed oscillators.

CSV now appends a hexadecimal `signals` field for M1/refresh/acknowledge/HALT/
stall/reset. Earlier trace hashes apply to the historical schema only. Upstream
Z80 output represents access strobes; idle/refresh rows do not dispatch devices.

## Native desktop checkpoint

`tests/smoke_desktop.ps1` passes on both boards with the unchanged staged guest
artifacts above: all three windows paint, serial-window DIR and VERA-window
adapter keyboard DIR complete, VERA output contains a nonuniform frame, and
base images remain unchanged. Reports/BMP previews are under
`output/emulator/desktop-smoke/4902cfb55a8d409b97ab9fc05fc28ee9/`.
`tests/test_presentation.c` supplies independent pixel/packet/sample expectations
for the functional renderer, host adapter translation and audio model. Native
MSVC/CMake and GCC unit checks pass. No audible speaker or physical controller
confirmation has been performed by the agent. Guest code remains unchanged.

Per-CPU settings checkpoint: 10 MHz defaults, the eight requested clock choices,
hidden-by-default optional serial, ROM/SD/STAGE0/SYSTEM/staged-folder selectors,
and CPU-dropdown restart are implemented. Settings tests cover persistence,
independent profiles, invalid values and paths with spaces. Desktop smoke tests
exercise CPU switching and restoration, failed ROM rollback, live clock changes
and serial hide/close behavior, with isolated INI files. Image tests verify
selected stage files keep the guest names and preserve existing images.

Desktop layout follow-up: VERA requests 1280x960 client pixels (2x), with the
panel alongside and optional 300px-high serial below both. Layout fits the
monitor work area; the shorter serial viewport follows its cursor. Native
checkboxes/labels use the same system background/font as other controls. Live
information collapses independently and its visibility persists per CPU;
expanded information can scroll on small screens. Smoke fixtures verify 2x
when space allows, panel/serial placement, compact information height and
restoration across CPU changes. The pacing button is now Real time/Turbo
(muted), independent of the emulated MHz selection.

## VERA polling/apps checkpoint

`tests/test_vera_timing.c` covers first and repeated VGA blank events, composer
counter lookahead/saturation, LINE compare/readback and the 40ns register delay,
W1C/AFLOW behavior, collision masks/priority and explicit test-only IRQ delivery.
Host rendering does not generate or acknowledge these events. Physical profiles
keep both CPU IRQ wires disconnected, matching the user-confirmed wiring.

At 10 MHz, unchanged VERA.COM passes status/version probing, 120-frame pulse
and noise tests (including left/right routing and all-channel stop), bitmap
bars/checker, tile demo/scroll, sprite show/move/hide and inset/full viewport
checks on both boards. GAME /verify loads all three asset files from FAT/SPI,
matches their VRAM bytes to the staged assets, responds to adapter keyboard and
SNES movement/Start, restores text and reports successful verification. Serial,
BMP, resampled WAV and guest-artifact hashes are saved by `tests/smoke_vera.ps1`
under `output/emulator/vera-apps/<run-id>/`. Base-image preservation is checked.
The harness types commands at a human pace; full-speed UART paste overrun is a
separate real-FIFO limitation. Guest code and staged binaries are unchanged.
The current native run under `output/emulator/vera-apps/d145845f489d4c0684ffe41479687859/`
produces identical initial GAME BMP files on both CPUs (SHA-256
`052fff706dd4e0818b7db4c6c04294c1bc325b3feab3e432ef356f0adc9340d8`).
The desktop regression under `output/emulator/desktop-smoke/fdded16c83354ae1b4232108e5c09260/`
passes the paused-panel and control-region invalidation checks on both CPUs.

The current acceptance matrix above supersedes the historical snapshot-renderer
limits: VRAM contention, renderer cutoff and VGA composition now run on clocked
pipelines with independent RTL fixtures. Flashed-module identity, board CDC
phase, alternate output modes/FX and physical analog/electrical measurements
remain open. These software results do not establish full silicon timing or
audible speaker equivalence.

Before claiming timing accuracy, record exact board/CPU/FPGA identity, clock
domains, source and firmware hashes, bus granularity, wait states, independent
vector results and hardware capture references. Unknowns remain open entries.
