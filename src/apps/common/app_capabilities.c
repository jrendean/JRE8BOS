#include "app_capabilities.h"

#if defined(_6502) || defined(_Z80)
static const app_capabilities_t board = {
    APP_CAP_VERA | APP_CAP_INPUT | APP_CAP_BANKS | APP_CAP_LCD | APP_CAP_LEDS |
    APP_CAP_PSG | APP_CAP_FRAME_POLL, 2, 0, 0, 4, 0
};
#else
static const app_capabilities_t board = {0,0,0,0,0,0};
#endif
const app_capabilities_t* app_capabilities_default(void) { return &board; }
