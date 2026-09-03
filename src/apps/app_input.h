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

/* Returns nonzero when event is a state update for the requested SNES port. */
unsigned char app_input_snes_state(const os_input_event_t* event,
                                   unsigned char port,
                                   unsigned int* state);

#endif
