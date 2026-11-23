#include "cpu_internal.h"
#include <stdlib.h>

/* Compile the unmodified upstream implementation in this translation unit. */
#define CHIPS_IMPL
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4244 4267)
#endif
#include "../../third_party/chips/w65c02.h"
#ifdef _MSC_VER
#pragma warning(pop)
#endif

typedef struct {
    emu_cpu base;
    w65c02_t core;
    uint64_t pins;
} emu_w65c02;

static void restart(emu_cpu *base)
{
    emu_w65c02 *cpu=(emu_w65c02 *)base;
    const w65c02_desc_t desc = { 0 };
    cpu->pins = w65c02_init(&cpu->core, &desc);
}

static emu_cpu_cycle tick_cycle(emu_cpu *base, emu_tick tick, emu_cpu_inputs inputs)
{
    emu_w65c02 *cpu=(emu_w65c02 *)base;
    emu_cpu_cycle cycle = { { tick, 0, EMU_MEMORY, EMU_READ, 0 }, false, false, 0 };
    bool idle;
    bool stalled=inputs.stall && (cpu->pins&W65C02_RW)!=0;
    cpu->pins &= ~(W65C02_IRQ | W65C02_NMI | W65C02_RDY);
    if (inputs.irq) cpu->pins |= W65C02_IRQ;
    if (inputs.nmi) cpu->pins |= W65C02_NMI;
    /* The core uses asserted RDY to mean stall, opposite the physical pin. */
    if (inputs.stall) cpu->pins |= W65C02_RDY;
    if (inputs.reset) cpu->pins |= W65C02_RES;
    idle = (cpu->core.stop_flag && !(cpu->pins & W65C02_RES)) ||
        (cpu->core.wait_flag && !(cpu->pins &
            (W65C02_IRQ | W65C02_NMI | W65C02_RES)));
    cpu->pins = w65c02_tick(&cpu->core, cpu->pins);
    cycle.active = !idle && !stalled;
    if(stalled) cycle.signals|=EMU_CPU_STALL;
    if(inputs.reset) cycle.signals|=EMU_CPU_RESET;
    cycle.sync = (cpu->pins & W65C02_SYNC) != 0;
    cycle.bus.address = W65C02_GET_ADDR(cpu->pins);
    cycle.bus.direction = (cpu->pins & W65C02_RW) ? EMU_READ : EMU_WRITE;
    cycle.bus.data = W65C02_GET_DATA(cpu->pins);
    return cycle;
}

static void response(emu_cpu *base, uint8_t data)
{
    emu_w65c02 *cpu=(emu_w65c02 *)base;
    W65C02_SET_DATA(cpu->pins, data);
}

static emu_cpu_state inspect(const emu_cpu *base)
{
    const emu_w65c02 *cpu=(const emu_w65c02 *)base;
    const w65c02_t *c = &cpu->core;
    emu_cpu_state result = {0};
    result.pc=c->PC; result.a=c->A; result.x=c->X; result.y=c->Y;
    result.s=c->S; result.p=c->P; result.board=EMU_6502; result.sp=(uint16_t)(0x100u|c->S);
    result.waiting=c->wait_flag!=0; result.stopped=c->stop_flag!=0;
    return result;
}

emu_cpu *emu_w65c02_create(void)
{
    static const emu_cpu_ops ops={restart,tick_cycle,response,inspect};
    emu_w65c02 *cpu=malloc(sizeof *cpu);
    if(!cpu) return NULL;
    cpu->base.ops=&ops; restart(&cpu->base); return &cpu->base;
}
