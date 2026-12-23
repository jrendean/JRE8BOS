/* Test-only architectural seeding; production adapter is compiled unchanged.
 * SingleStepTests Z80 data is NMOS-derived; see VECTOR_TESTS.md. */
#include "../src/cpu/z80.c"
#include <string.h>
#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

EXPORT int vector_z80(uint16_t *regs,uint8_t *memory,uint16_t *ports,unsigned count)
{
    emu_z80 cpu; emu_cpu_inputs inputs={0}; unsigned i,transactions=0;
    emu_cpu_cycle cycle;
    if(!count || count>128) return -1;
    memset(&cpu,0,sizeof cpu);
    cpu.pins=z80_prefetch(&cpu.core,regs[0]);
    cpu.core.sp=regs[1]; cpu.core.af=regs[2]; cpu.core.bc=regs[3];
    cpu.core.de=regs[4]; cpu.core.hl=regs[5]; cpu.core.ix=regs[6]; cpu.core.iy=regs[7];
    cpu.core.af2=regs[8]; cpu.core.bc2=regs[9]; cpu.core.de2=regs[10]; cpu.core.hl2=regs[11];
    cpu.core.ir=regs[12]; cpu.core.wz=regs[13]; cpu.core.im=(uint8_t)regs[14];
    cpu.core.iff1=regs[15]!=0; cpu.core.iff2=regs[16]!=0;
    cpu.core.flags_written=regs[17]!=0;
    for(i=0;i<=count;++i) {
        cycle=tick_cycle(&cpu.base,i,inputs);
        if(i==count) {
            if(!cycle.sync || cpu.core.prefix_active) return (int)i+1;
            break;
        }
        if(cycle.active) {
            uint8_t value;
            if(cycle.bus.space==EMU_IO) {
                if(transactions || cycle.bus.address!=ports[0] ||
                    (cycle.bus.direction==EMU_WRITE)!=(ports[2]!=0)) return -2;
                value=(uint8_t)ports[1];
                if(cycle.bus.direction==EMU_WRITE && value!=cycle.bus.data) return -3;
                ++transactions;
            } else {
                value=memory[cycle.bus.address];
                if(cycle.bus.direction==EMU_WRITE) memory[cycle.bus.address]=cycle.bus.data;
            }
            if(cycle.bus.direction==EMU_READ) response(&cpu.base,value);
        }
    }
    /* The core repeats the HALT fetch at the opcode address. The fixture's
     * architectural PC points past HALT, even while its bus keeps repeating. */
    regs[0]=(uint16_t)(cycle.bus.address+((cpu.pins&Z80_HALT)?1:0));
    regs[1]=cpu.core.sp; regs[2]=cpu.core.af;
    regs[3]=cpu.core.bc; regs[4]=cpu.core.de; regs[5]=cpu.core.hl;
    regs[6]=cpu.core.ix; regs[7]=cpu.core.iy; regs[8]=cpu.core.af2;
    regs[9]=cpu.core.bc2; regs[10]=cpu.core.de2; regs[11]=cpu.core.hl2;
    regs[12]=cpu.core.ir; regs[13]=cpu.core.wz; regs[14]=cpu.core.im;
    regs[15]=(uint16_t)cpu.core.iff1; regs[16]=(uint16_t)cpu.core.iff2;
    return transactions==ports[3]?0:-4;
}
