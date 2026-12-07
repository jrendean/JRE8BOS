#include "app_editor.h"
#include <string.h>
unsigned char app_editor_load(app_editor_state*);
unsigned char app_editor_command(app_editor_state*);
void app_editor_prepare(app_editor_state*);
/* Loaded only for bounded history/register/search work. Document and work
 * transfers still use the fixed frontend's low-RAM bounce buffers. */
static void execute(app_editor_state* s) {
    unsigned int at,end,column,rows,length;
    s->checkpoint=app_editor_checkpoint; /* This module owns the active callback. */
    switch(s->action) {
    case APP_EDITOR_INSERT:
        if(app_editor_insert(s,s->action_reg)) {if(s->action_flag) --s->cursor;s->repaint=1;}
        break;
    case APP_EDITOR_POINT:
        at=s->top;rows=s->operator_count>>4;if(!rows) break;length=app_text_length(&s->text);
        while(--rows) {end=app_editor_line_end(s,at);if(end==length){at=length;break;}at=end+1;}
        end=app_editor_line_end(s,at);column=(s->count>>3)+s->left;
        s->cursor=at+(column>end-at?end-at:column);s->group=0;
        if(!app_text_move_gap(&s->text,s->cursor)) strcpy(s->message,"Storage error");break;
    case APP_EDITOR_COMMAND: s->operation=app_editor_command(s);app_editor_prepare(s);break;
    case APP_EDITOR_LOAD: s->loaded=1;s->load_error=(unsigned char)!app_editor_load(s);break;
    case APP_EDITOR_DELETE: app_editor_delete(s,s->action_at,s->action_n,s->action_reg,s->action_flag);break;
    case APP_EDITOR_COPY: app_editor_copy(s,s->action_at,s->action_n,s->action_reg,s->action_flag);break;
    case APP_EDITOR_PASTE: app_editor_paste(s,s->action_reg,s->action_flag,s->action_n);break;
    case APP_EDITOR_UNDO: app_editor_undo_change(s);break;
    case APP_EDITOR_FIND:
        if(app_editor_find(s,s->action_pattern,s->action_flag))
            while(--s->action_repeat) if(!app_editor_find(s,"",s->action_flag)) break;
        break;
    }
    s->action=0;
}
const app_editor_library_api app_overlay_api={{app_overlay_store},execute};
