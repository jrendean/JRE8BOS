#ifndef JRE8EMU_TEST_CPU_FIXTURE_H
#define JRE8EMU_TEST_CPU_FIXTURE_H
#include "jre8emu/cpu.h"
#include <stdio.h>
#include <stdlib.h>

/* Shared transport only. Each consumer owns its programs and independent
 * expected results; this flat bus makes no board/timing accuracy claim. */
typedef struct {
    uint8_t memory[65536];
    unsigned writes;
    uint16_t last_write;
    uint16_t last_fetch;
} cpu_fixture;

static emu_cpu_state cpu_fixture_execute(emu_cpu *cpu,cpu_fixture *fixture,bool writable)
{
    emu_cpu_inputs inputs={0}; unsigned tick;
    fixture->writes=0; fixture->last_write=0; fixture->last_fetch=0;
    emu_cpu_restart(cpu);
    for(tick=1;tick<=256;++tick) {
        emu_cpu_cycle cycle=emu_cpu_tick(cpu,tick,inputs);
        emu_cpu_state state;
        if(cycle.active) {
            if(cycle.bus.space!=EMU_MEMORY || cycle.bus.address>65535 ||
               (cycle.bus.direction!=EMU_READ && (!writable || cycle.bus.direction!=EMU_WRITE))) {
                fprintf(stderr,"Unexpected CPU-fixture bus transaction\n"); exit(1);
            }
            if(cycle.bus.direction==EMU_READ) emu_cpu_read_response(cpu,fixture->memory[cycle.bus.address]);
            else {
                fixture->memory[cycle.bus.address]=cycle.bus.data;
                fixture->last_write=(uint16_t)cycle.bus.address; ++fixture->writes;
            }
        }
        state=emu_cpu_inspect(cpu);
        if(state.stopped || state.waiting) return state;
        if(cycle.active && cycle.sync && cycle.bus.direction==EMU_READ) fixture->last_fetch=(uint16_t)cycle.bus.address;
    }
    fprintf(stderr,"CPU fixture did not reach STP/HALT\n"); exit(1);
}
#endif
