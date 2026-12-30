#include "app_input.h"

void app_input_reset(app_input_state_t* s) {
    unsigned int i;
    unsigned char* bytes = (unsigned char*)s;
    for (i = 0; i < sizeof(*s); ++i) bytes[i] = 0;
}
void app_input_begin_frame(app_input_state_t* s) {
    unsigned char i;
    s->mouse_x = s->mouse_y = s->wheel = 0;
    s->buttons_pressed = s->buttons_released = 0;
    s->character = s->navigation = s->commands = 0;
    s->input_lost = 0;
    for (i = 0; i < 4; ++i) s->pressed[i] = s->released[i] = 0;
}
#include "app_input_decode.inc"
