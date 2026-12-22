#include "cpu_internal.h"
#include <stdlib.h>
emu_cpu *emu_cpu_create(emu_board_id board)
{
    switch(board) {
    case EMU_6502: return emu_w65c02_create();
    case EMU_Z80: return emu_z80_create();
    default: return NULL;
    }
}
void emu_cpu_destroy(emu_cpu *cpu) { free(cpu); }
void emu_cpu_restart(emu_cpu *cpu) { cpu->ops->restart(cpu); }
emu_cpu_cycle emu_cpu_tick(emu_cpu *cpu,emu_tick tick,emu_cpu_inputs inputs)
{ return cpu->ops->tick(cpu,tick,inputs); }
void emu_cpu_read_response(emu_cpu *cpu,uint8_t data) { cpu->ops->response(cpu,data); }
emu_cpu_state emu_cpu_inspect(const emu_cpu *cpu) { return cpu->ops->inspect(cpu); }
void emu_cpu_serialize(emu_cpu *cpu,emu_state_stream *stream) { cpu->ops->serialize(cpu,stream); }
