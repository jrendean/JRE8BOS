#include "app_editor.h"
#include "app_common.h"
#ifdef APP_EDITOR_MODELESS
/* EDIT reuses VI-only count/prefix fields for bounded pointer units and button
 * edges. Eight counts per column and sixteen per row match the 8x16 text cells. */
static unsigned int mouse_axis(unsigned int old,int delta,unsigned int limit) {
    int value=(int)old+delta;return value<0?0:((unsigned int)value>limit?limit:(unsigned int)value);
}
static int mouse(const os_input_event_t* event) {
    app_editor_state* s=app_editor_display;unsigned char before=s->register_pending;
    if(event->device!=INPUT_ADAPTER_DEV_MOUSE) return -1;
    if(event->type==INPUT_ADAPTER_MSG_MOUSE_MOVE) {
        s->count=mouse_axis(s->count,(int)(signed char)event->value_lo,623);
        s->operator_count=mouse_axis(s->operator_count,-(int)(signed char)event->value_hi,383);
        s->register_pending|=128;return APP_EDITOR_POINTER;
    }
    if(event->type==INPUT_ADAPTER_MSG_MOUSE_BTN) {
        s->register_pending=(unsigned char)(128|(event->value_lo&1));
        if((event->value_lo&1) && !(before&1)) return APP_EDITOR_CLICK;
    }
    return -1;
}
#endif
int app_editor_input(void) {
    os_input_event_t event;
    if(!app_input_poll(&event)) return -1;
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
unsigned char app_editor_checkpoint(app_editor_state* v) {
    int key;
    if(v->key_count==8) return 0; /* Do not consume a key we cannot retain. */
    key=app_editor_input();if(key==3 || key==27) return 1;
    if(key>=0) {v->keys[(v->key_head+v->key_count)&7]=(unsigned int)key;++v->key_count;}
    return 0;
}
