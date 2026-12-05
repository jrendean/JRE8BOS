#ifndef BASIC_MOUSE_QUEUE_H
#define BASIC_MOUSE_QUEUE_H
#include "app_common.h"
/* Fixed Z80 storage: retain relative movement while overlays are replaced. */
/* Foreground-only. Push returns 0 for unhandled events, 1 for retained motion,
 * or 2 after accumulator overflow discards all pending deltas (caller reports
 * input loss). A global loss marker also clears pending motion but returns 0
 * so the ordinary event queue can deliver that marker. Pop emits signed-byte
 * move/wheel chunks; this is not the SDK's saturating per-sample reducer. */
unsigned char basic_mouse_push(const os_input_event_t* event);
unsigned char basic_mouse_pop(os_input_event_t* event);
void basic_mouse_reset(void);
#endif
