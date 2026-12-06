#include "app_editor.h"
#include <string.h>
/* UI-side calls only record work. The fixed frontend swaps modules after the
 * UI returns; no function can return into code that has just been replaced. */
static unsigned char request(app_editor_state* s,unsigned char action,unsigned int at,unsigned int n,unsigned char reg,unsigned char flag) {
    s->action=action;s->action_at=at;s->action_n=n;s->action_reg=reg;s->action_flag=flag;return 1;
}
unsigned char app_editor_delete(app_editor_state* s,unsigned int at,unsigned int n,unsigned char reg,unsigned char lines) {
    return request(s,APP_EDITOR_DELETE,at,n,reg,lines);
}
unsigned char app_editor_copy(app_editor_state* s,unsigned int at,unsigned int n,unsigned char reg,unsigned char lines) {
    return request(s,APP_EDITOR_COPY,at,n,reg,lines);
}
unsigned char app_editor_paste(app_editor_state* s,unsigned char reg,unsigned char before,unsigned int repeat) {
    return request(s,APP_EDITOR_PASTE,0,repeat,reg,before);
}
unsigned char app_editor_undo_change(app_editor_state* s) {return request(s,APP_EDITOR_UNDO,0,0,0,0);}
unsigned char app_editor_find(app_editor_state* s,const char* pattern,unsigned char back) {
    if(s->action==APP_EDITOR_FIND && !pattern[0]) {++s->action_repeat;return 1;}
    if(strlen(pattern)>=sizeof s->action_pattern) {strcpy(s->message,"Search limit: 31 bytes");return 0;}
    strcpy(s->action_pattern,pattern);s->action_repeat=1;
    return request(s,APP_EDITOR_FIND,0,0,0,back);
}
