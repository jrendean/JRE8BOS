# CPU adapter boundary

`w65c02.c` and `z80.c` wrap pinned `floooh/chips` cores. The public `cpu.h`
interface hides upstream types and reports each cycle's bus request and SYNC.
The runner applies the board decoder/MMU and feeds read data into the next
CPU tick. See [selection](../../docs/CPU_SELECTION.md) and
[provenance](../../third_party/chips/README.md) for license and known limits.

`emu_cpu_restart` reinitializes the core (deterministic cold construction); it
does not model a physical warm reset. `inputs.reset` requests the upstream
reset sequence with documented instruction-boundary limitations. IRQ/NMI are
logical asserted levels; `stall` maps to the upstream software RDY convention.
Wait/stop periods do not repeat synthetic accesses to side-effecting devices.

The Z80 adapter separates memory/I/O requests, marks M1/refresh/HALT, maps WAIT
and routes interrupt acknowledge to a dedicated runner callback. Default board
IRQs remain disconnected. Its logical reset holds execution and restarts at
0000 on release. Exact variant, full instruction suites, half phases, physical
reset duration/register preservation and BUSREQ/BUSACK remain acceptance work.
