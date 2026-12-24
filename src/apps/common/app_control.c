#include "app_control.h"

/* Transient startup clears BSS on every launch on both current CPUs. */
static unsigned char aborted;

unsigned char app_control_event_is_abort(const os_input_event_t* event) {
    return (unsigned char)(event != 0 &&
        event->type == INPUT_ADAPTER_MSG_KEY_CHAR &&
        event->device == INPUT_ADAPTER_DEV_KEYBOARD && event->value_lo == 3);
}

unsigned char app_control_poll_abort(void) {
    os_input_event_t event;

    if (!aborted && os->input_poll(&event)) {
        aborted = app_control_event_is_abort(&event);
    }
    return aborted;
}

unsigned char app_control_aborted(void) {
    return aborted;
}
