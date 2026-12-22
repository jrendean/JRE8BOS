#ifndef JRE8EMU_CPU_H
#define JRE8EMU_CPU_H

#include "board.h"
typedef struct emu_cpu emu_cpu;
typedef struct emu_state_stream emu_state_stream;
typedef struct {
    bool irq, nmi, stall, reset;
} emu_cpu_inputs;
typedef struct {
    uint16_t pc;
    uint8_t a, x, y, s, p;
    bool waiting, stopped, instruction_boundary;
    emu_board_id board;
    uint16_t sp, bc, de, hl, ix, iy, af2, bc2, de2, hl2;
    uint8_t i, r, im;
    bool iff1, iff2;
} emu_cpu_state;
enum {
    EMU_CPU_M1=1, EMU_CPU_REFRESH=2, EMU_CPU_INT_ACK=4,
    EMU_CPU_HALT=8, EMU_CPU_STALL=16, EMU_CPU_RESET=32
};
typedef struct {
    emu_bus_access bus;
    bool active, sync;
    uint32_t signals;
} emu_cpu_cycle;

/* No upstream types escape these adapters. */
emu_cpu *emu_cpu_create(emu_board_id board);
void emu_cpu_destroy(emu_cpu *cpu);
void emu_cpu_restart(emu_cpu *cpu);
emu_cpu_cycle emu_cpu_tick(emu_cpu *cpu, emu_tick tick, emu_cpu_inputs inputs);
void emu_cpu_read_response(emu_cpu *cpu, uint8_t data);
emu_cpu_state emu_cpu_inspect(const emu_cpu *cpu);
void emu_cpu_serialize(emu_cpu *cpu,emu_state_stream *stream);

#endif
