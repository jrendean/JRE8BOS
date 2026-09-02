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
unsigned char sys_input_get_event_nonblocking(sys_input_event_t* event);
void sys_input_get_event(sys_input_event_t* event);
unsigned char sys_input_poll_adapter_event(input_adapter_message_t* event);

#endif
