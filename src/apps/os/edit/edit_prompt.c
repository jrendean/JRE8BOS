#include "edit.h"
/* Small confirmation/search policy shares the dialog ABI without bringing
 * directory browsing into prompts or VI. The active UI owns every painted cell. */
static void paint(app_editor_state* s,edit_panel_fn panel,edit_cursor_fn cursor) {
    unsigned char mode=s->command_mode;
    panel(7,14,50,mode=='/'?"Find: ":mode=='Q'?"Discard all? Y/N: ":"Discard file? Y/N: ",0,1);
    panel(8,14,50,"",0,0);panel(9,14,50,s->command,mode=='/',0);
    panel(10,14,50,mode=='/'?"[ OK ]        [ Cancel ]":"[ Yes ]       [ No ]",0,0);
    panel(11,14,50,"",0,2);cursor(mode=='/'?16+s->command_length:18,mode=='/'?9:10);
}
static int key(app_editor_state* s,int value) {
    unsigned char x=(unsigned char)(s->count>>3),y=(unsigned char)(s->operator_count>>4);
    if(value!=APP_EDITOR_CLICK) return value;
    if(y!=10) return -1;
    if(x>=16 && x<=23) return s->command_mode=='/'?'\r':'y';
    return x>=30 && x<=40?27:-1;
}
const edit_dialog_api app_overlay_api={paint,key};
