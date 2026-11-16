#ifndef APP_CONTROL_H
#define APP_CONTROL_H

#include "os.h"

/* Interactive consumers test their own events; this predicate consumes nothing. */
unsigned char app_control_event_is_abort(const os_input_event_t* event);
/* Busy commands may discard one unrelated event per checkpoint. Abort latches. */
unsigned char app_control_poll_abort(void);
/* Inspect the latch without consuming another event (for failure reporting). */
unsigned char app_control_aborted(void);

#endif
