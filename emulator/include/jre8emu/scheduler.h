#ifndef JRE8EMU_SCHEDULER_H
#define JRE8EMU_SCHEDULER_H

#include "bus.h"
#define EMU_EVENT_CAPACITY 16
typedef emu_result (*emu_event_fn)(void *context, emu_tick tick);
typedef struct {
    emu_tick deadline;
    unsigned priority;
    bool armed;
    emu_event_fn callback;
    void *context;
} emu_event;
typedef struct {
    emu_tick now;
    bool dispatching;
    unsigned count;
    emu_event events[EMU_EVENT_CAPACITY];
} emu_scheduler;

void emu_scheduler_init(emu_scheduler *scheduler);
/* Stable registration order breaks ties after deadline and priority (low first). */
int emu_scheduler_add(emu_scheduler *scheduler, unsigned priority,
                      emu_event_fn callback, void *context);
emu_result emu_scheduler_arm(emu_scheduler *scheduler, int id, emu_tick tick);
/* Inclusive deadline. Callbacks must arm future times to prevent zero-time loops.
 * On callback error, stop at its deadline; no future events are dispatched. */
emu_result emu_scheduler_run(emu_scheduler *scheduler, emu_tick until);

/* Rational period in base ticks, preserving fractional phase without floats.
 * Periods <1 tick are rejected. A machine must choose a sufficient base clock. */
typedef struct {
    emu_tick next;
    uint64_t whole, fraction, denominator, remainder;
} emu_clock;
emu_result emu_clock_init(emu_clock *clock, emu_tick origin,
                         uint64_t numerator, uint64_t denominator);
emu_result emu_clock_next(emu_clock *clock);

#endif
