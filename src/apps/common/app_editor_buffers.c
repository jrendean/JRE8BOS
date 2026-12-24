#include "app_editor.h"
#include "app_overlay.h"
#include <string.h>
static void capture(app_editor_state* s,app_editor_buffer* b) {
    b->gap_start=s->text.gap_start;b->gap_end=s->text.gap_end;b->fault=s->text.fault;
    b->cursor=s->cursor;b->top=s->top;b->left=s->left;b->object=s->object;
    b->dirty=s->dirty;b->loaded=s->loaded;b->load_error=s->load_error;b->undo=s->undo;strcpy(b->path,s->path);
}
static void activate(app_editor_state* s,const app_editor_buffer* b) {
    s->text.gap_start=b->gap_start;s->text.gap_end=b->gap_end;s->text.fault=b->fault;s->text.cache_size=0;
    s->cursor=b->cursor;s->top=b->top;s->left=b->left;s->object=b->object;
    s->dirty=b->dirty;s->loaded=b->loaded;s->load_error=b->load_error;s->undo=b->undo;strcpy(s->path,b->path);
    s->group=s->marked=0;s->repaint=1;s->slot^=1;
}
unsigned char app_editor_switch(app_editor_state* s) {
#ifdef APP_EDITOR_PORTABLE_SCRATCH
    /* Portable linked images may occupy the hardware's fixed scratch address. */
    app_editor_buffer previous;
#else
    /* Nonreentrant, no I/O: share flat scratch above the 79-byte render line. */
#define previous (*(app_editor_buffer*)(APP_OVERLAY_SCRATCH+80))
#endif
    if(s->other.object==255) {strcpy(s->message,"Only one buffer");return 0;}
    capture(s,&previous);activate(s,&s->other);s->other=previous;return 1;
}
#undef previous
void app_editor_adopt(app_editor_state* s,unsigned char object,const char* path) {
    if(object==255) {app_editor_switch(s);return;}
    capture(s,&s->other);s->slot^=1;s->object=object;
    s->text.gap_start=s->cursor=s->top=s->left=0;s->text.gap_end=s->text.capacity;
    s->text.cache_size=s->text.fault=s->dirty=s->loaded=s->load_error=s->undo.valid=s->group=s->marked=0;
    strcpy(s->path,path);s->repaint=1;
}
void app_editor_close(app_editor_state* s) {app_editor_switch(s);s->other.object=255;}
#ifndef APP_EDITOR_DEFER
unsigned char app_editor_any_dirty(const app_editor_state* s) {
    return s->dirty || (s->other.object!=255 && s->other.dirty);
}
void app_editor_list(app_editor_state* s) {
    strcpy(s->message,s->slot?"2* ":"1* ");if(s->path[0]) strcat(s->message,s->path);else strcat(s->message,"[untitled]");
    if(s->dirty) strcat(s->message,"+");
    if(s->other.object!=255) {strcat(s->message,s->slot?" | 1 ":" | 2 ");if(s->other.path[0]) strcat(s->message,s->other.path);else strcat(s->message,"[untitled]");if(s->other.dirty) strcat(s->message,"+");}
}

#endif
