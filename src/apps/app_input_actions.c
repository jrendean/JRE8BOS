#include "app_input.h"

unsigned char app_input_key_down(const app_input_state_t* s,
    unsigned char scan, unsigned char extended) {
    unsigned char index = (unsigned char)((scan >> 3) + (extended ? 32 : 0));
    return (unsigned char)((s->keys[index] & (1 << (scan & 7))) != 0);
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
