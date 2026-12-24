#include "app_common.h"
#include "app_control.h"
#include "app_graphics_session.h"
#include "app_bitmap.h"
#include "app_bitmap_text.h"
#include <string.h>
static app_graphics_session_t session;
static unsigned char label(unsigned char x,unsigned char y,const char* text,unsigned char color) {
    app_bitmap_text_cursor cursor;
    cursor.x=x; cursor.y=y; cursor.foreground=color; cursor.background=1;
    return app_bitmap_text(&cursor,(const unsigned char*)text,(unsigned int)strlen(text),app_control_poll_abort);
}
void transient_main(void) {
    os_input_event_t event; unsigned char failed=0;
    app_puts("TEXTDEMO: wait for the blue screen; Q/Esc/Ctrl-C exits\n");
    if(!app_graphics_capture(&session,0)) { app_exit(1); return; }
    app_vera_set_bitmap_mode(0x10000UL);
    if(!app_bitmap_clear(1,app_control_poll_abort) ||
       !label(2,2,"SHARED BITMAP TEXT",15) ||
       !label(2,5,"40 columns x 30 rows; existing 8x8 font",14) ||
       !label(2,8,"BASIC and C use the same renderer.",15) ||
       !label(2,12,"Q / ESC / CTRL-C: RETURN TO SHELL",15)) failed=1;
    while(!failed) {
        if(!app_input_poll(&event)) continue;
        if(app_control_event_is_abort(&event) || (event.type==INPUT_ADAPTER_MSG_KEY_CHAR &&
           (event.value_lo=='q' || event.value_lo=='Q' || event.value_lo==27))) break;
    }
    app_graphics_restore(&session); app_exit(failed);
}
