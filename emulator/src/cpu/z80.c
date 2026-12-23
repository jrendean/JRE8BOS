#include "cpu_internal.h"
#include <stdlib.h>
#define CHIPS_IMPL
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4201 4244 4267 4702)
#endif
#include "../../third_party/chips/z80.h"
#ifdef _MSC_VER
#pragma warning(pop)
#endif

typedef struct {
    emu_cpu base;
    z80_t core;
    uint64_t pins;
    bool resetting;
} emu_z80;

static void restart(emu_cpu *base)
{
    emu_z80 *cpu=(emu_z80 *)base;
    cpu->pins=z80_init(&cpu->core); cpu->resetting=false;
}

static emu_cpu_cycle tick_cycle(emu_cpu *base,emu_tick tick,emu_cpu_inputs inputs)
{
    emu_z80 *cpu=(emu_z80 *)base;
    emu_cpu_cycle cycle={{tick,0,EMU_MEMORY,EMU_READ,0},false,false,0};
    uint64_t pins;
    /* Upstream has no physical RESET pin model. Hold execution in reset and
     * start at 0000 on release; pulse qualification remains an accuracy gap. */
    if(inputs.reset) {
        if(!cpu->resetting) cpu->pins=z80_reset(&cpu->core);
        cpu->resetting=true; cycle.signals=EMU_CPU_RESET; return cycle;
    }
    cpu->resetting=false;
    cpu->pins&=~(Z80_INT|Z80_NMI|Z80_WAIT);
    if(inputs.irq) cpu->pins|=Z80_INT;
    if(inputs.nmi) cpu->pins|=Z80_NMI;
    if(inputs.stall) cpu->pins|=Z80_WAIT;
    pins=z80_tick(&cpu->core,cpu->pins); cpu->pins=pins;
    cycle.bus.address=Z80_GET_ADDR(pins); cycle.bus.data=Z80_GET_DATA(pins);
    cycle.bus.space=(pins&Z80_IORQ)?EMU_IO:EMU_MEMORY;
    cycle.bus.direction=(pins&Z80_WR)?EMU_WRITE:EMU_READ;
    cycle.active=((pins&(Z80_MREQ|Z80_IORQ))!=0) && ((pins&(Z80_RD|Z80_WR))!=0);
    cycle.sync=(pins&(Z80_M1|Z80_RD))==(Z80_M1|Z80_RD);
    if(pins&Z80_M1) cycle.signals|=EMU_CPU_M1;
    if(pins&Z80_RFSH) cycle.signals|=EMU_CPU_REFRESH;
    if((pins&(Z80_M1|Z80_IORQ))==(Z80_M1|Z80_IORQ)) cycle.signals|=EMU_CPU_INT_ACK;
    if(pins&Z80_HALT) cycle.signals|=EMU_CPU_HALT;
    if(inputs.stall) cycle.signals|=EMU_CPU_STALL;
    return cycle;
}

static void response(emu_cpu *base,uint8_t data)
{
    emu_z80 *cpu=(emu_z80 *)base;
    Z80_SET_DATA(cpu->pins,data);
}

static emu_cpu_state inspect(const emu_cpu *base)
{
    const emu_z80 *cpu=(const emu_z80 *)base; const z80_t *c=&cpu->core;
    emu_cpu_state s={0};
    s.board=EMU_Z80; s.pc=c->pc; s.a=c->a; s.p=c->f; s.s=(uint8_t)c->sp;
    s.sp=c->sp; s.bc=c->bc; s.de=c->de; s.hl=c->hl; s.ix=c->ix; s.iy=c->iy;
    s.af2=c->af2; s.bc2=c->bc2; s.de2=c->de2; s.hl2=c->hl2;
    s.i=c->i; s.r=c->r; s.im=c->im; s.iff1=c->iff1; s.iff2=c->iff2;
    s.waiting=(cpu->pins&Z80_HALT)!=0;
    s.instruction_boundary=(cpu->pins&(Z80_M1|Z80_RD))==(Z80_M1|Z80_RD) && !c->prefix_active;
    return s;
}

static void serialize(emu_cpu *base,emu_state_stream *s)
{
    emu_z80 *c=(emu_z80 *)base;
#define F(M,W) EMU_FIELD(emu_z80,M,W)
    static const emu_state_field fields[]={F(core.step,2),F(core.addr,2),F(core.dlatch,1),F(core.opcode,1),
        F(core.hlx_idx,1),EMU_BOOL(emu_z80,core.prefix_active),F(core.pins,8),F(core.int_bits,8),
        F(core.pc,2),F(core.af,2),F(core.bc,2),F(core.de,2),F(core.hl,2),F(core.ix,2),F(core.iy,2),
        F(core.wz,2),F(core.sp,2),F(core.ir,2),F(core.af2,2),F(core.bc2,2),F(core.de2,2),F(core.hl2,2),
        F(core.im,1),EMU_BOOL(emu_z80,core.iff1),EMU_BOOL(emu_z80,core.iff2),F(pins,8),EMU_BOOL(emu_z80,resetting)};
#undef F
    EMU_FIELDS(s,c,fields);
    if(s->version>=3) {
        static const emu_state_field history[]={EMU_BOOL(emu_z80,core.q),EMU_BOOL(emu_z80,core.flags_written)};
        EMU_FIELDS(s,c,history);
    }
    if(s->reading && (c->core.hlx_idx>2 || c->core.im>2)) s->failed=true;
}
emu_cpu *emu_z80_create(void)
{
    static const emu_cpu_ops ops={restart,tick_cycle,response,inspect,serialize};
    emu_z80 *cpu=malloc(sizeof *cpu);
    if(!cpu) return NULL;
    cpu->base.ops=&ops; restart(&cpu->base); return &cpu->base;
}
