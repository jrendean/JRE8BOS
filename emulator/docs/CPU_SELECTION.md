# CPU adapter selection

2026-12-22 acceptance: [bounded conformance](CPU_CONFORMANCE.md) covers
6,137,301 independent arithmetic/addressing/control/bit vectors through
the public adapters. The original integration checkpoints below retain their
scope. All 2,540,000 supplied WDC and 1,604,000 supplied Z80 external cases
now pass; see [coverage and limits](VECTOR_TESTS.md). Twelve physical decimal
6502 and twelve Z80 SCF/CCF results match. Electrical timing remains unverified.

Decision, 2026-11-23: use the pinned `floooh/chips` W65C02S core for initial
65C02 execution. This is independent of the X16 emulator and does not commit
the project to this core for final timing acceptance.

| Candidate | Assessment |
| --- | --- |
| [chips W65C02S](https://github.com/floooh/chips/blob/f2b6715cbfe80bb796f38f96b6f5c248e5c85558/chips/w65c02.h) | Selected: C, standalone header, zlib license, exposed address/data/RW/SYNC and IRQ/NMI/stall/reset inputs, one bus access per tick. Upstream describes independent opcode/vector testing. See provenance for limits. |
| [vrEmu6502](https://github.com/visrealm/vrEmu6502) | Supports WDC instructions, C99, MIT. Inspected `vrEmu6502Tick` executes addressing/instruction handlers together and counts down remaining cycles, so it does not provide the bus interleaving required here without major changes. |
| X16 CPU | Previously inspected instruction-batched core; not selected. Only VERA-related X16 reuse remains proposed. |

The adapter hides upstream types behind `cpu.h`. CPU cycles use the same board
decoder and MMU as direct tests. Normal ROM execution begins with reset and
performs vector reads through the board bus. There is no forced guest PC,
file-system interception, or OS call interception.

`runner.h` schedules CPU cycles on a configurable nanosecond timeline, with a
rational period accumulator. Fractional edges round down to the nearest base
tick without accumulating drift. Equal-deadline device callbacks run by lower
priority number, then registration order; CPU priority is 100. Future pin/line
events should precede CPU sampling. The user confirms both boards run at 10 MHz;
the desktop defaults to this and offers per-CPU clock overrides. The headless
runner still requires an explicit frequency. Frequencies above the base tick rate
are rejected. This is not yet a physical multi-clock/half-phase board model.

Local tests cover reset-vector/stack reads, CMOS INC's read/read/write sequence,
banking during instruction execution, valid BCD arithmetic, IRQ level and NMI
edge behavior, masked IRQ wake from WAI, STP, rational time and scheduler ties.
Full independent opcode suites, reset pulse behavior, stall/write timing,
extra pins, wait states and hardware comparisons remain open. Do not promote
these integration tests to a full CPU-conformance or cycle-accuracy claim.

## Z80 execution checkpoint

Selected the standalone `floooh/chips` Z80 header at the same pinned revision,
under the same zlib license. It exposes memory/I/O access strobes, M1, refresh,
WAIT, HALT, INT and NMI on individual T-states, fitting the existing runner.
The adapter shares the existing decoder, MMU and peripherals with the 65C02.
Normal execution starts at 0000. No guest file or OS services are intercepted.

Local fixtures cover DD/FD/CB/ED prefixes, indexed rotates, LDIR, valid DAA,
high-byte I/O aliases, side-effecting FIFO reads, banking during execution,
WAIT/HALT, reset, IM0/1/2, EI delay and NMI edges. Interrupt acknowledge bypasses
normal I/O decoding and requires an explicit runner callback; absent one, the
runner stops as unimplemented. Default board IRQ routing stays disconnected.
Real guest ROM/STAGE0/SYSTEM reach the shell and pass DIR/DATE/BANK VERIFY.

This is functional parity for those workloads. Complete independent opcode
suites, undocumented behavior, exact installed CPU variant, BUSREQ/BUSACK,
physical reset qualification/register preservation and measured timing remain
open. Logical reset holds execution and restarts at 0000 on release. The core
register unions assume a little endian host. See third-party provenance.
