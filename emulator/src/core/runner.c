#include "jre8emu/runner.h"
#include <inttypes.h>
#include <string.h>

static emu_result cpu_event(void *context, emu_tick tick)
{
    emu_runner *r = context;
    emu_result result = emu_machine_advance(r->machine, tick);
    emu_cpu_inputs inputs = r->inputs;
    if (result != EMU_OK) return result;
    inputs.irq = inputs.irq || (r->machine->uart_irq_connected && emu_uart_irq(&r->machine->uart));
    inputs.irq = inputs.irq || (r->machine->vera_irq_connected && emu_vera_irq(&r->machine->vera));
    r->last = emu_cpu_tick(r->cpu, tick, inputs);
    ++r->cycles;
    if (r->last.signals & EMU_CPU_INT_ACK) {
        result = r->int_ack ? r->int_ack(r->int_ack_context,tick,&r->last.bus.data) : EMU_UNIMPLEMENTED;
        if(result==EMU_OK) emu_cpu_read_response(r->cpu,r->last.bus.data);
    } else if (r->last.active) {
        result = emu_machine_access(r->machine, &r->last.bus);
        if (result == EMU_OK && r->last.bus.direction == EMU_READ)
            emu_cpu_read_response(r->cpu, r->last.bus.data);
    } else r->machine->now = tick;
    if (r->trace) r->trace(r->trace_context, &r->last, result);
    if (result != EMU_OK) return result;
    result = emu_clock_next(&r->clock);
    if (result != EMU_OK) return result;
    return emu_scheduler_arm(&r->scheduler, r->cpu_event, r->clock.next);
}

emu_result emu_runner_init(emu_runner *r, emu_machine *machine, uint64_t cpu_hz)
{
    emu_result result;
    memset(r, 0, sizeof *r);
    if (machine->board->id != EMU_6502 && machine->board->id != EMU_Z80) return EMU_UNIMPLEMENTED;
    result = emu_clock_init(&r->clock, machine->now, EMU_TICKS_PER_SECOND, cpu_hz);
    if (result != EMU_OK) return result;
    r->cpu = emu_cpu_create(machine->board->id);
    if (!r->cpu) return EMU_INVALID;
    r->machine = machine;
    emu_scheduler_init(&r->scheduler);
    r->scheduler.now = machine->now;
    r->cpu_event = emu_scheduler_add(&r->scheduler, 100, cpu_event, r);
    result = emu_clock_next(&r->clock);
    if (result == EMU_OK)
        result = emu_scheduler_arm(&r->scheduler, r->cpu_event, r->clock.next);
    if (result != EMU_OK) emu_runner_destroy(r);
    return result;
}

void emu_runner_destroy(emu_runner *r)
{
    emu_cpu_destroy(r->cpu);
    r->cpu = NULL;
}

emu_result emu_runner_cycles(emu_runner *r, uint64_t count)
{
    uint64_t end;
    if (!r->cpu || r->faulted) return EMU_INVALID;
    if (UINT64_MAX - r->cycles < count) return EMU_OVERFLOW;
    end = r->cycles + count;
    while (r->cycles < end) {
        emu_result result = emu_scheduler_run(&r->scheduler, r->clock.next);
        if (result != EMU_OK) {
            r->faulted = true;
            return result;
        }
    }
    return EMU_OK;
}

const char *emu_result_name(emu_result result)
{
    switch (result) {
    case EMU_OK: return "ok";
    case EMU_UNIMPLEMENTED: return "unimplemented";
    case EMU_UNMAPPED: return "unmapped";
    case EMU_BAD_TIME: return "bad-time";
    case EMU_INVALID: return "invalid";
    case EMU_OVERFLOW: return "overflow";
    case EMU_IO_ERROR: return "io-error";
    default: return "unknown";
    }
}

void emu_trace_csv_header(FILE *file)
{
    fputs("tick_ns,active,sync,space,direction,address,data,result,signals\n", file);
}

void emu_trace_csv(void *context, const emu_cpu_cycle *cycle, emu_result result)
{
    FILE *file = context;
    fprintf(file, "%" PRIu64 ",%u,%u,%s,%s,%04" PRIX32 ",%02X,%s,%02" PRIX32 "\n",
        cycle->bus.tick, (unsigned)cycle->active, (unsigned)cycle->sync,
        cycle->bus.space == EMU_MEMORY ? "memory" : "io",
        cycle->bus.direction == EMU_READ ? "read" : "write",
        cycle->bus.address, (unsigned)cycle->bus.data, emu_result_name(result),cycle->signals);
}
