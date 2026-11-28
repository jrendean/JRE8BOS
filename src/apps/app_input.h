#ifndef APP_INPUT_H
#define APP_INPUT_H

#include "app_common.h"

#define APP_SNES_B       0x0001u
#define APP_SNES_Y       0x0002u
#define APP_SNES_SELECT  0x0004u
#define APP_SNES_START   0x0008u
#define APP_SNES_UP      0x0010u
#define APP_SNES_DOWN    0x0020u
#define APP_SNES_LEFT    0x0040u
#define APP_SNES_RIGHT   0x0080u
#define APP_SNES_A       0x0100u
#define APP_SNES_X       0x0200u
#define APP_SNES_L       0x0400u
#define APP_SNES_R       0x0800u

#define APP_ACTION_LEFT    0x01
#define APP_ACTION_RIGHT   0x02
#define APP_ACTION_UP      0x04
#define APP_ACTION_DOWN    0x08
#define APP_ACTION_CONFIRM 0x10
#define APP_ACTION_PAUSE   0x20
#define APP_ACTION_QUIT    0x40

typedef struct {
    unsigned char keys[64]; /* Set-2: 256 normal + 256 E0 bits. */
    unsigned int snes[4], pressed[4], released[4];
    int mouse_x, mouse_y, wheel; /* Accumulated relative deltas, saturated. */
    unsigned char buttons, buttons_pressed, buttons_released, known_ports;
    unsigned char character, navigation, commands, input_lost;
} app_input_state_t;

void app_input_reset(app_input_state_t* state);
/* Call once per simulation step, before applying that step's events. */
void app_input_begin_frame(app_input_state_t* state);
void app_input_apply(app_input_state_t* state, const os_input_event_t* event);
unsigned char app_input_key_down(const app_input_state_t* state,
    unsigned char scan, unsigned char extended);
/* Default actions: WASD/arrows, space/enter, P, Q/Escape; SNES edges for menus.
 * Directional presses/character/navigation impulses latch for the current step,
 * including a down/up pair drained together; held keys continue next step. */
unsigned char app_input_actions(const app_input_state_t* state, unsigned char port);
/* Add a signed 16-bit delta and clamp to 0..maximum, without signed overflow. */
unsigned int app_input_move_axis(unsigned int position, int delta, unsigned int maximum);

/* Returns nonzero when event is a state update for the requested SNES port. */
unsigned char app_input_snes_state(const os_input_event_t* event,
                                   unsigned char port,
                                   unsigned int* state);

#endif
