#include "jre8emu/scheduler.h"
#include <string.h>

void emu_scheduler_init(emu_scheduler *s)
{
    memset(s, 0, sizeof *s);
}

int emu_scheduler_add(emu_scheduler *s, unsigned priority,
                      emu_event_fn callback, void *context)
{
    unsigned id = s->count;
    if (!callback || id == EMU_EVENT_CAPACITY || s->dispatching) return -1;
    s->events[id].priority = priority;
    s->events[id].callback = callback;
    s->events[id].context = context;
    ++s->count;
    return (int)id;
}

emu_result emu_scheduler_arm(emu_scheduler *s, int id, emu_tick tick)
{
    if (id < 0 || (unsigned)id >= s->count) return EMU_INVALID;
    if (tick < s->now || (s->dispatching && tick == s->now)) return EMU_BAD_TIME;
    s->events[id].deadline = tick;
    s->events[id].armed = true;
    return EMU_OK;
}

emu_result emu_scheduler_run(emu_scheduler *s, emu_tick until)
{
    if (s->dispatching) return EMU_INVALID;
    if (until < s->now) return EMU_BAD_TIME;
    for (;;) {
        int best = -1;
        unsigned i;
        emu_event *event;
        emu_result result;
        for (i = 0; i < s->count; ++i) {
            emu_event *candidate = &s->events[i];
            if (!candidate->armed || candidate->deadline > until) continue;
            if (best < 0 || candidate->deadline < s->events[best].deadline ||
                (candidate->deadline == s->events[best].deadline &&
                 candidate->priority < s->events[best].priority)) best = (int)i;
        }
        if (best < 0) break;
        event = &s->events[best];
        s->now = event->deadline;
        event->armed = false;
        s->dispatching = true;
        result = event->callback(event->context, s->now);
        s->dispatching = false;
        if (result != EMU_OK) return result;
    }
    s->now = until;
    return EMU_OK;
}

emu_result emu_clock_init(emu_clock *c, emu_tick origin,
                         uint64_t numerator, uint64_t denominator)
{
    if (!denominator || numerator < denominator) return EMU_INVALID;
    c->next = origin;
    c->whole = numerator / denominator;
    c->fraction = numerator % denominator;
    c->denominator = denominator;
    c->remainder = 0;
    return EMU_OK;
}

emu_result emu_clock_next(emu_clock *c)
{
    emu_tick delta = c->whole;
    uint64_t remainder = c->remainder;
    if (c->fraction && remainder >= c->denominator - c->fraction) {
        remainder -= c->denominator - c->fraction;
        if (delta == UINT64_MAX) return EMU_OVERFLOW;
        ++delta;
    } else remainder += c->fraction;
    if (UINT64_MAX - c->next < delta) return EMU_OVERFLOW;
    c->next += delta;
    c->remainder = remainder;
    return EMU_OK;
}
