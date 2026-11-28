#include "app_input.h"

unsigned char app_input_snes_state(const os_input_event_t* event,
                                   unsigned char port,
                                   unsigned int* state) {
    if (!event || !state || port < 1 || port > 4 ||
        event->type != INPUT_ADAPTER_MSG_SNES_STATE || event->device != port) {
        return 0;
    }

    *state = (unsigned int)event->value_lo |
             ((unsigned int)event->value_hi << 8);
    return 1;
}
