#ifndef APP_GRAPHICS_SESSION_H
#define APP_GRAPHICS_SESSION_H

#include "app_vera_gfx.h"

typedef struct {
    app_vera_display_state_t display;
    unsigned char viewport[4], captured, owns_psg;
} app_graphics_session_t;

/* State must start zeroed. Capture before any palette/display mutation. Only
 * one session may own VERA. Sprite zero is leased and hidden on return. */
unsigned char app_graphics_capture(app_graphics_session_t* session, unsigned char owns_psg);
/* Idempotent cleanup; restore palette/viewport, shell text and clear its map.
 * Console map/font/cursor bytes must be protected by the range check below. */
void app_graphics_restore(app_graphics_session_t* session);
/* Canonical shell recovery when a caller's saved session cannot be read. */
void app_graphics_recover_console(void);
unsigned char app_graphics_asset_range(unsigned long address, unsigned int length);

#endif
