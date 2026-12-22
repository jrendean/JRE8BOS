#ifndef JRE8EMU_CPU_INTERNAL_H
#define JRE8EMU_CPU_INTERNAL_H
#include "jre8emu/cpu.h"
#include "jre8emu/state.h"
typedef struct {
    void (*restart)(emu_cpu *cpu);
    emu_cpu_cycle (*tick)(emu_cpu *cpu,emu_tick tick,emu_cpu_inputs inputs);
    void (*response)(emu_cpu *cpu,uint8_t data);
    emu_cpu_state (*inspect)(const emu_cpu *cpu);
    void (*serialize)(emu_cpu *cpu,emu_state_stream *stream);
} emu_cpu_ops;
struct emu_cpu { const emu_cpu_ops *ops; };
emu_cpu *emu_w65c02_create(void);
emu_cpu *emu_z80_create(void);
#endif
