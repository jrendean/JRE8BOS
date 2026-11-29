#ifndef BASIC_MOUSE_QUEUE_H
#define BASIC_MOUSE_QUEUE_H
#include "app_common.h"
/* Fixed Z80 storage: retain relative movement while overlays are replaced. */
unsigned char basic_mouse_push(const os_input_event_t* event);
unsigned char basic_mouse_pop(os_input_event_t* event);
void basic_mouse_reset(void);
#endif
