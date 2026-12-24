#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_editor.h"
#include "app_file_picker.h"
#include <string.h>
static unsigned char message(app_editor_state* v,const char* text){strcpy(v->message,text);return APP_EDITOR_EDIT;}
unsigned char app_editor_command(app_editor_state* v) {
    char* argument;unsigned char mode=v->command_mode;
    v->command_mode=0;
    if(mode=='/' || mode=='?') {
        v->search_back=(unsigned char)(mode=='?');app_editor_find(v,v->command,v->search_back);return APP_EDITOR_EDIT;
    }
    argument=strchr(v->command,' ');
    if(argument) {*argument++=0;while(*argument==' ') ++argument;if(!*argument) argument=0;}
    if(!strcmp(v->command,"q!")) return APP_EDITOR_QUIT;
    if(!strcmp(v->command,"q")) {
        if(!app_editor_any_dirty(v)) return APP_EDITOR_QUIT;
        return message(v,"Unsaved changes; :w to save or :q! to discard");
    }
    if(!strcmp(v->command,"w") || !strcmp(v->command,"wq") || !strcmp(v->command,"saveas")) {
        if(v->text.fault) return message(v,"Storage error: cannot save");
        if(!argument && !strcmp(v->command,"saveas")) return message(v,"Usage: :saveas path");
        if(argument && strlen(argument)>=sizeof v->requested) return message(v,"Path too long");
        v->requested[0]=0;if(argument) strcpy(v->requested,argument);
        v->quit_after_save=(unsigned char)!strcmp(v->command,"wq");return APP_EDITOR_SAVE;
    }
    if(v->pick && !strcmp(v->command,"browse")) {
        unsigned char picked;
        v->requested[0]=0;
        /* Colon commands run in VI normal mode; EDIT stays modeless/insert. */
        picked=v->pick(v->requested,"*",v->insert?APP_PICKER_EMBEDDED:APP_PICKER_PLAIN);
        /* This survives prepare/adopt/rollback, which may replace repaint.
         * The restored UI must invalidate its shadow before dispatching OPEN. */
        v->resume=2;
        v->repaint=3;
        if(picked!=APP_PICKER_SELECTED) return message(v,picked==APP_PICKER_ERROR?"Cannot load OS/FPICK.OVL":"Open cancelled");
        return APP_EDITOR_OPEN;
    }
    if(!strcmp(v->command,"e")) {
        if(!argument || strlen(argument)>=sizeof v->requested) return message(v,"Usage: :e path (two buffers maximum)");
        strcpy(v->requested,argument);return APP_EDITOR_OPEN;
    }
    if(!strcmp(v->command,"bn") || !strcmp(v->command,"bnext")) {app_editor_switch(v);return APP_EDITOR_EDIT;}
    if(!strcmp(v->command,"b1") || !strcmp(v->command,"b2")) {
        if(v->slot!=(unsigned char)(v->command[1]-'1')) app_editor_switch(v);return APP_EDITOR_EDIT;
    }
    if(!strcmp(v->command,"buffers") || !strcmp(v->command,"ls")) {app_editor_list(v);return APP_EDITOR_EDIT;}
    if(!strcmp(v->command,"bd!") || !strcmp(v->command,"bd")) {
        if(v->dirty && !v->command[2]) return message(v,"Unsaved changes; :w or :bd! to discard");
        return APP_EDITOR_CLOSE;
    }
    return message(v,"Commands: :w [path] :saveas path :e path :bn :b1 :b2 :bd :q!");
}
/* Resolve paths while the library is mapped, before the frontend can allocate
 * a buffer or replace a file. A failed save never adopts its requested name. */
void app_editor_prepare(app_editor_state* s) {
    char resolved[OS_PATH_MAX];
    if(s->operation!=APP_EDITOR_OPEN && s->operation!=APP_EDITOR_SAVE) return;
    /* Stored buffer names are already canonical root-relative paths. Only
     * newly typed names are resolved against the current shell directory. */
    if(s->requested[0]) {
        if(!app_path_resolve(s->requested,resolved,sizeof resolved,1)) resolved[0]=0;
    } else strcpy(resolved,s->path);
    if(!resolved[0]) {
        strcpy(s->message,"Invalid path");s->operation=0;return;
    }
    if(s->operation==APP_EDITOR_OPEN) {
        if(!app_strcmp(resolved,s->path)) {strcpy(s->message,"Already open");s->operation=0;}
        else if(s->other.object!=255) {
            if(!app_strcmp(resolved,s->other.path)) app_editor_switch(s);
            else strcpy(s->message,"Two buffers open; close one first");
            s->operation=0;
        }
    } else if(s->other.object!=255 && !app_strcmp(resolved,s->other.path)) {
        strcpy(s->message,"Path open in other buffer");s->operation=0;
    }
    strcpy(s->requested,resolved);
    /* The writer reads the contiguous prefix. Relocate only in the library,
     * leaving the UI's compiled gap primitive as a resident typing fast path. */
    if(s->operation==APP_EDITOR_SAVE && !app_text_move_gap(&s->text,app_text_length(&s->text))) {
        strcpy(s->message,"Storage error: cannot save");s->operation=0;
    }
}
