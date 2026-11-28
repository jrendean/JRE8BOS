#include "app_input.h"

static int signed_byte(unsigned char value) {
    return value & 0x80 ? (int)value - 256 : (int)value;
}
static int accumulate(int old, int delta) {
    if (delta > 0 && old > 32767 - delta) return 32767;
    if (delta < 0 && old < -32767 - delta) return -32767;
    return old + delta;
}
static unsigned char key_direction(unsigned char scan, unsigned char extended) {
    if (extended) {
        switch (scan) {
        case 0x6B: return APP_ACTION_LEFT;
        case 0x74: return APP_ACTION_RIGHT;
        case 0x75: return APP_ACTION_UP;
        case 0x72: return APP_ACTION_DOWN;
        }
    } else {
        switch (scan) {
        case 0x1C: return APP_ACTION_LEFT;
        case 0x23: return APP_ACTION_RIGHT;
        case 0x1D: return APP_ACTION_UP;
        case 0x1B: return APP_ACTION_DOWN;
        }
    }
    return 0;
}
static unsigned char character_direction(unsigned char c) {
    switch (c) {
    case 'a': case 'A': return APP_ACTION_LEFT;
    case 'd': case 'D': return APP_ACTION_RIGHT;
    case 'w': case 'W': return APP_ACTION_UP;
    case 's': case 'S': return APP_ACTION_DOWN;
    }
    return 0;
}
static unsigned char navigation_direction(unsigned char nav) {
    switch (nav) {
    case INPUT_ADAPTER_KEY_LEFT: return APP_ACTION_LEFT;
    case INPUT_ADAPTER_KEY_RIGHT: return APP_ACTION_RIGHT;
    case INPUT_ADAPTER_KEY_UP: return APP_ACTION_UP;
    case INPUT_ADAPTER_KEY_DOWN: return APP_ACTION_DOWN;
    }
    return 0;
}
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
unsigned char app_input_key_down(const app_input_state_t* s,
    unsigned char scan, unsigned char extended) {
    unsigned char index = (unsigned char)((scan >> 3) + (extended ? 32 : 0));
    return (unsigned char)((s->keys[index] & (1 << (scan & 7))) != 0);
}
void app_input_apply(app_input_state_t* s, const os_input_event_t* e) {
    unsigned char index, mask;
    unsigned int value, previous;
    if (!e) return;
    if (e->type == INPUT_ADAPTER_MSG_STATUS && e->device == INPUT_ADAPTER_DEV_KEYBOARD &&
        e->value_lo == INPUT_ADAPTER_STATUS_INPUT_LOST && !e->value_hi) {
        app_input_reset(s);
        s->input_lost = 1;
        return;
    }
    if (e->device == INPUT_ADAPTER_DEV_KEYBOARD) {
        if (e->type == INPUT_ADAPTER_MSG_KEY_DOWN || e->type == INPUT_ADAPTER_MSG_KEY_UP) {
            if (e->value_hi > 1) return;
            index = (unsigned char)((e->value_lo >> 3) + (e->value_hi ? 32 : 0));
            mask = (unsigned char)(1 << (e->value_lo & 7));
            if (e->type == INPUT_ADAPTER_MSG_KEY_DOWN) {
                s->keys[index] |= mask;
                s->commands |= key_direction(e->value_lo, e->value_hi);
            }
            else s->keys[index] &= (unsigned char)~mask;
        } else if (e->type == INPUT_ADAPTER_MSG_KEY_CHAR) {
            s->character = e->value_lo;
            s->commands |= character_direction(e->value_lo);
            if (e->value_lo == ' ' || e->value_lo == 13) s->commands |= APP_ACTION_CONFIRM;
            if (e->value_lo == 'p' || e->value_lo == 'P') s->commands |= APP_ACTION_PAUSE;
            if (e->value_lo == 'q' || e->value_lo == 'Q' || e->value_lo == 27 || e->value_lo == 3)
                s->commands |= APP_ACTION_QUIT;
        }
        else if (e->type == INPUT_ADAPTER_MSG_KEY_NAV) {
            s->navigation = e->value_lo;
            s->commands |= navigation_direction(e->value_lo);
        }
    } else if (e->type == INPUT_ADAPTER_MSG_SNES_STATE && e->device >= 1 && e->device <= 4) {
        index = (unsigned char)(e->device - 1);
        value = (unsigned int)e->value_lo | ((unsigned int)e->value_hi << 8);
        previous = s->snes[index];
        s->pressed[index] |= value & (unsigned int)~previous;
        s->released[index] |= previous & (unsigned int)~value;
        s->snes[index] = value;
        s->known_ports |= (unsigned char)(1 << index);
    } else if (e->device == INPUT_ADAPTER_DEV_MOUSE) {
        if (e->type == INPUT_ADAPTER_MSG_MOUSE_MOVE) {
            s->mouse_x = accumulate(s->mouse_x, signed_byte(e->value_lo));
            s->mouse_y = accumulate(s->mouse_y, signed_byte(e->value_hi));
        } else if (e->type == INPUT_ADAPTER_MSG_MOUSE_WHEEL && !e->value_hi)
            s->wheel = accumulate(s->wheel, signed_byte(e->value_lo));
        else if (e->type == INPUT_ADAPTER_MSG_MOUSE_BTN) {
            s->buttons_pressed |= e->value_lo & (unsigned char)~s->buttons;
            s->buttons_released |= s->buttons & (unsigned char)~e->value_lo;
            s->buttons = e->value_lo;
        }
    }
}

unsigned int app_input_move_axis(unsigned int position, int delta, unsigned int maximum) {
    unsigned int magnitude;
    if (position > maximum) position = maximum;
    if (delta < 0) {
        /* -(INT_MIN) overflows on 16-bit targets; offset before negating. */
        magnitude = (unsigned int)(-(delta + 1)) + 1u;
        return magnitude > position ? 0 : position - magnitude;
    }
    magnitude = (unsigned int)delta;
    return magnitude > maximum - position ? maximum : position + magnitude;
}
unsigned char app_input_actions(const app_input_state_t* s, unsigned char port) {
    unsigned char actions = s->commands, c = s->character;
    unsigned int held = 0, edge = 0;
    if (port >= 1 && port <= 4) { held = s->snes[port-1]; edge = s->pressed[port-1]; }
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (app_input_key_down(s,0x1C,0) || app_input_key_down(s,0x6B,1) ||
        c == 'a' || s->navigation == INPUT_ADAPTER_KEY_LEFT || (held & APP_SNES_LEFT)) actions |= APP_ACTION_LEFT;
    if (app_input_key_down(s,0x23,0) || app_input_key_down(s,0x74,1) ||
        c == 'd' || s->navigation == INPUT_ADAPTER_KEY_RIGHT || (held & APP_SNES_RIGHT)) actions |= APP_ACTION_RIGHT;
    if (app_input_key_down(s,0x1D,0) || app_input_key_down(s,0x75,1) ||
        c == 'w' || s->navigation == INPUT_ADAPTER_KEY_UP || (held & APP_SNES_UP)) actions |= APP_ACTION_UP;
    if (app_input_key_down(s,0x1B,0) || app_input_key_down(s,0x72,1) ||
        c == 's' || s->navigation == INPUT_ADAPTER_KEY_DOWN || (held & APP_SNES_DOWN)) actions |= APP_ACTION_DOWN;
    if (c == ' ' || c == 13 || (edge & (APP_SNES_A | APP_SNES_B)) ||
        (s->buttons_pressed & 1)) actions |= APP_ACTION_CONFIRM;
    if (c == 'p' || (edge & APP_SNES_START)) actions |= APP_ACTION_PAUSE;
    if (c == 'q' || c == 27 || c == 3 || (edge & APP_SNES_SELECT)) actions |= APP_ACTION_QUIT;
    return actions;
}
