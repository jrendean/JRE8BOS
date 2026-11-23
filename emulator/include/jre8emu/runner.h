#ifndef JRE8EMU_RUNNER_H
#define JRE8EMU_RUNNER_H

#include "cpu.h"
#include "machine.h"
#include "scheduler.h"
#include <stdio.h>

/* Nanosecond base ticks; explicit CPU frequency is simulation configuration,
 * not a claim about the installed oscillator. One CPU cycle per event. */
#define EMU_TICKS_PER_SECOND UINT64_C(1000000000)
typedef void (*emu_trace_fn)(void *context, const emu_cpu_cycle *cycle,
                             emu_result result);
typedef emu_result (*emu_int_ack_fn)(void *context, emu_tick tick, uint8_t *data);
typedef struct {
    emu_machine *machine;
    emu_cpu *cpu;
    emu_scheduler scheduler;
    emu_clock clock;
    emu_cpu_inputs inputs;
    emu_cpu_cycle last;
    emu_trace_fn trace;
    void *trace_context;
    emu_int_ack_fn int_ack;
    void *int_ack_context;
    uint64_t cycles;
    int cpu_event;
    bool faulted;
} emu_runner;

emu_result emu_runner_init(emu_runner *runner, emu_machine *machine,
                           uint64_t cpu_hz);
void emu_runner_destroy(emu_runner *runner);
emu_result emu_runner_cycles(emu_runner *runner, uint64_t count);
void emu_trace_csv_header(FILE *file);
void emu_trace_csv(void *file, const emu_cpu_cycle *cycle, emu_result result);
const char *emu_result_name(emu_result result);

#endif
