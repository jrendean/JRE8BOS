#include "app_editor.h"
#include "app_common.h"
int app_editor_input(void) {
    os_input_event_t event;
    if(!app_input_poll(&event) || event.device!=INPUT_ADAPTER_DEV_KEYBOARD) return -1;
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
