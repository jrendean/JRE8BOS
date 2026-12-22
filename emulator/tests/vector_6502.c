/* Test-only seeding of the production adapter. No fixture API enters runtime.
 * External fixture contract: SingleStepTests/65x02; see VECTOR_TESTS.md. */
#include "../src/cpu/w65c02.c"
#include <string.h>
#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

/* Registers: PC,S,A,X,Y,P. Trace triples: address,data,write. The initial
 * opcode fetch is already pending at entry; the last tick commits the tested
 * instruction and produces the next fetch, which is outside its trace. */
EXPORT int vector_6502(uint16_t *regs,uint8_t *memory,uint16_t *trace,unsigned count)
{
    emu_w65c02 cpu; emu_cpu_inputs inputs={0}; unsigned i;
    if(!count || count>64) return -1;
    memset(&cpu,0,sizeof cpu);
    cpu.core.PC=regs[0]; cpu.core.S=(uint8_t)regs[1];
    cpu.core.A=(uint8_t)regs[2]; cpu.core.X=(uint8_t)regs[3];
    cpu.core.Y=(uint8_t)regs[4]; cpu.core.P=(uint8_t)regs[5];
    cpu.pins=W65C02_SYNC|W65C02_RW|regs[0]; cpu.core.PINS=cpu.pins;
    response(&cpu.base,memory[regs[0]]);
    trace[0]=regs[0]; trace[1]=memory[regs[0]]; trace[2]=0;
    for(i=1;i<=count;++i) {
        emu_cpu_cycle cycle=tick_cycle(&cpu.base,i,inputs);
        if(i<count) {
            if(cycle.sync) return (int)i;
            trace[i*3]=cycle.bus.address;
            trace[i*3+1]=cycle.bus.direction==EMU_WRITE?cycle.bus.data:memory[cycle.bus.address];
            trace[i*3+2]=(uint16_t)(cycle.bus.direction==EMU_WRITE);
            if(cycle.bus.direction==EMU_WRITE) memory[cycle.bus.address]=cycle.bus.data;
            else response(&cpu.base,memory[cycle.bus.address]);
        } else if(!cycle.sync && !cpu.core.wait_flag && !cpu.core.stop_flag) return (int)i+1;
    }
    regs[0]=cpu.core.PC; regs[1]=cpu.core.S; regs[2]=cpu.core.A;
    regs[3]=cpu.core.X; regs[4]=cpu.core.Y; regs[5]=cpu.core.P;
    return 0;
}
