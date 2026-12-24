#ifndef SYS_INPUT_H
#define SYS_INPUT_H

#include "driver_input_adapter.h"

typedef enum {
    SYS_INPUT_EVENT_CHAR = 1,
    SYS_INPUT_EVENT_LEFT,
    SYS_INPUT_EVENT_RIGHT,
    SYS_INPUT_EVENT_UP,
    SYS_INPUT_EVENT_DOWN,
    SYS_INPUT_EVENT_BACKSPACE,
    SYS_INPUT_EVENT_ENTER
} sys_input_event_type_t;

typedef struct {
    sys_input_event_type_t type;
    char character;
} sys_input_event_t;

void sys_input_init(void);
/* No wait for first input. A received serial ESC permits one bounded ~8.7 ms
 * CSI lookahead; expiry returns literal ESC. See docs/sdk/SERIAL_INPUT.md. */
unsigned char sys_input_get_event_nonblocking(sys_input_event_t* event);
void sys_input_get_event(sys_input_event_t* event);
unsigned char sys_input_poll_event(input_adapter_message_t* event);
/* Resident policy; the public event/vector ABI remains unchanged. */
void sys_input_set_wheel_inverted(unsigned char inverted);
void sys_input_preferences_invalidate(void);
void sys_input_preferences_reload(void);

#endif
