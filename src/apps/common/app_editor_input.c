#include "app_editor.h"
#include "app_common.h"
#ifdef APP_EDITOR_MODELESS
#include "app_pointer.h"
#endif
#ifdef APP_EDITOR_MODELESS
/* EDIT reuses VI-only count/prefix fields for bounded pointer units and button
 * edges. Eight counts per column and sixteen per row match the 8x16 text cells. */
static int mouse(const os_input_event_t* event) {
    app_editor_state* s=app_editor_display;unsigned char before=s->register_pending;
    if(event->device!=INPUT_ADAPTER_DEV_MOUSE) return -1;
    if(event->type==INPUT_ADAPTER_MSG_MOUSE_MOVE) {
        s->count=app_pointer_axis(s->count,(int)(signed char)event->value_lo,639);
        s->operator_count=app_pointer_axis(s->operator_count,-(int)(signed char)event->value_hi,399);
        s->register_pending|=128;
        return (before&3)==3?APP_EDITOR_DRAG:APP_EDITOR_POINTER;
    }
    if(event->type==INPUT_ADAPTER_MSG_MOUSE_BTN) {
        s->register_pending=(unsigned char)(128|(event->value_lo&1)|((event->value_lo&1)?before&2:0));
        if((event->value_lo&1) && !(before&1)) return APP_EDITOR_CLICK;
    }
    return -1;
}
#endif
int app_editor_input(void) {
    os_input_event_t event;
    if(!app_input_poll(&event)) return -1;
#ifdef APP_EDITOR_LIBRARY
    /* A button/status consumed during ELIB work must end the cached gesture;
     * otherwise a lost release could make later motion continue dragging. */
    if(event.type==INPUT_ADAPTER_MSG_MOUSE_BTN || event.type==INPUT_ADAPTER_MSG_STATUS) return APP_EDITOR_POINTER;
#endif
#ifdef APP_EDITOR_MODELESS
    if(event.device==INPUT_ADAPTER_DEV_MOUSE && event.type==INPUT_ADAPTER_MSG_MOUSE_WHEEL && !event.value_hi && event.value_lo)
        return (signed char)event.value_lo>0?APP_EDITOR_SCROLL_UP:APP_EDITOR_SCROLL_DOWN;
#endif
#ifdef APP_EDITOR_MODELESS
    if(event.type==INPUT_ADAPTER_MSG_STATUS) {
        app_editor_display->register_pending=0;return -1;
    }
#endif
    if(event.device!=INPUT_ADAPTER_DEV_KEYBOARD) {
#ifdef APP_EDITOR_MODELESS
        return mouse(&event);
#else
        return -1;
#endif
    }
    if(event.type==INPUT_ADAPTER_MSG_KEY_CHAR) return event.value_lo;
    if(event.type==INPUT_ADAPTER_MSG_KEY_NAV && event.value_lo>=1 && event.value_lo<=4) return 255+event.value_lo;
    if(event.type==INPUT_ADAPTER_MSG_KEY_DOWN) {
        if(event.value_lo==0x09) return APP_EDITOR_F10;
        if(event.value_lo==0x04) return APP_EDITOR_F3;
        if(event.value_lo==0x05) return APP_EDITOR_F1;
        if(event.value_lo==0x0B) return APP_EDITOR_F6;
    }
    return -1;
}
#ifndef APP_EDITOR_DEFER
unsigned char app_editor_checkpoint(app_editor_state* v) {
    int key;
    if(v->key_count==8) return 0; /* Do not consume a key we cannot retain. */
    key=app_editor_input();if(key==3 || key==27) return 1;
#ifdef APP_EDITOR_LIBRARY
    if(key==APP_EDITOR_POINTER) {v->register_pending=0;return 0;}
#endif
    if(key>=0) {v->keys[(v->key_head+v->key_count)&7]=(unsigned int)key;++v->key_count;}
    return 0;
}
#endif
