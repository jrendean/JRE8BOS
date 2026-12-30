/* The SDK uses pointer parameters. A memory-constrained app can bind
 * both objects at link time, avoiding indirect loads on 8-bit targets. */
static int signed_byte(unsigned char value) {
    return value & 0x80 ? (int)value - 256 : (int)value;
}
static int accumulate(int old, int delta) {
    if (delta > 0 && old > 32767 - delta) return 32767;
    if (delta < 0 && old < -32767 - delta) return -32767;
    return old + delta;
}
/* Maps scan codes, characters and navigation codes to command edges. */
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
#ifdef INPUT_STATE
static void decode_input(void) {
#else
#define INPUT_INDIRECT
#define INPUT_STATE state
#define INPUT_EVENT event
#define INPUT_RESET() app_input_reset(state)
void app_input_apply(app_input_state_t* state, const os_input_event_t* event) {
#endif
    unsigned char index, mask;
    unsigned int value, previous;
#ifdef INPUT_INDIRECT
    if (!event) return;
#undef INPUT_INDIRECT
#endif
    if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_STATUS && INPUT_EVENT->device == INPUT_ADAPTER_DEV_KEYBOARD &&
        INPUT_EVENT->value_lo == INPUT_ADAPTER_STATUS_INPUT_LOST && !INPUT_EVENT->value_hi) {
        INPUT_RESET();
        INPUT_STATE->input_lost = 1;
        return;
    }
    if (INPUT_EVENT->device == INPUT_ADAPTER_DEV_KEYBOARD) {
        if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_KEY_DOWN || INPUT_EVENT->type == INPUT_ADAPTER_MSG_KEY_UP) {
            if (INPUT_EVENT->value_hi > 1) return;
            index = (unsigned char)((INPUT_EVENT->value_lo >> 3) + (INPUT_EVENT->value_hi ? 32 : 0));
            mask = (unsigned char)(1 << (INPUT_EVENT->value_lo & 7));
            if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_KEY_DOWN) {
                INPUT_STATE->keys[index] |= mask;
                INPUT_STATE->commands |= key_direction(INPUT_EVENT->value_lo, INPUT_EVENT->value_hi);
            }
            else INPUT_STATE->keys[index] &= (unsigned char)~mask;
        } else if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_KEY_CHAR) {
            INPUT_STATE->character = INPUT_EVENT->value_lo;
            INPUT_STATE->commands |= character_direction(INPUT_EVENT->value_lo);
            if (INPUT_EVENT->value_lo == ' ' || INPUT_EVENT->value_lo == 13) INPUT_STATE->commands |= APP_ACTION_CONFIRM;
            if (INPUT_EVENT->value_lo == 'p' || INPUT_EVENT->value_lo == 'P') INPUT_STATE->commands |= APP_ACTION_PAUSE;
            if (INPUT_EVENT->value_lo == 'q' || INPUT_EVENT->value_lo == 'Q' || INPUT_EVENT->value_lo == 27 || INPUT_EVENT->value_lo == 3)
                INPUT_STATE->commands |= APP_ACTION_QUIT;
        }
        else if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_KEY_NAV) {
            INPUT_STATE->navigation = INPUT_EVENT->value_lo;
            INPUT_STATE->commands |= navigation_direction(INPUT_EVENT->value_lo);
        }
    } else if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_SNES_STATE && INPUT_EVENT->device >= 1 && INPUT_EVENT->device <= 4) {
        index = (unsigned char)(INPUT_EVENT->device - 1);
        value = (unsigned int)INPUT_EVENT->value_lo | ((unsigned int)INPUT_EVENT->value_hi << 8);
        previous = INPUT_STATE->snes[index];
        INPUT_STATE->pressed[index] |= value & (unsigned int)~previous;
        INPUT_STATE->released[index] |= previous & (unsigned int)~value;
        INPUT_STATE->snes[index] = value;
        INPUT_STATE->known_ports |= (unsigned char)(1 << index);
    } else if (INPUT_EVENT->device == INPUT_ADAPTER_DEV_MOUSE) {
        if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_MOUSE_MOVE) {
            INPUT_STATE->mouse_x = accumulate(INPUT_STATE->mouse_x, signed_byte(INPUT_EVENT->value_lo));
            INPUT_STATE->mouse_y = accumulate(INPUT_STATE->mouse_y, signed_byte(INPUT_EVENT->value_hi));
        } else if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_MOUSE_WHEEL && !INPUT_EVENT->value_hi)
            INPUT_STATE->wheel = accumulate(INPUT_STATE->wheel, signed_byte(INPUT_EVENT->value_lo));
        else if (INPUT_EVENT->type == INPUT_ADAPTER_MSG_MOUSE_BTN) {
            INPUT_STATE->buttons_pressed |= INPUT_EVENT->value_lo & (unsigned char)~INPUT_STATE->buttons;
            INPUT_STATE->buttons_released |= INPUT_STATE->buttons & (unsigned char)~INPUT_EVENT->value_lo;
            INPUT_STATE->buttons = INPUT_EVENT->value_lo;
        }
    }
}
#undef INPUT_STATE
#undef INPUT_EVENT
#undef INPUT_RESET
