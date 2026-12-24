#include "app_editor.h"
#include "app_overlay.h"
#include <string.h>
#include <stddef.h>
/* Copy only the three shared runs, never pointers/cache/slot state. Keep the
 * private layouts unchanged and check both ends of each run on every port. */
typedef char editor_position_run[(offsetof(app_editor_state,left)-offsetof(app_editor_state,cursor)==2*sizeof(unsigned int) && offsetof(app_editor_buffer,left)-offsetof(app_editor_buffer,cursor)==2*sizeof(unsigned int))?1:-1];
typedef char editor_flag_run[(offsetof(app_editor_state,load_error)-offsetof(app_editor_state,object)==3 && offsetof(app_editor_buffer,load_error)-offsetof(app_editor_buffer,object)==3)?1:-1];
static void capture(app_editor_state* s,app_editor_buffer* b) {
    b->gap_start=s->text.gap_start;b->gap_end=s->text.gap_end;b->fault=s->text.fault;
    memcpy(&b->cursor,&s->cursor,3*sizeof s->cursor);
    memcpy(&b->object,&s->object,4);
    b->undo=s->undo;strcpy(b->path,s->path);
}
static void activate(app_editor_state* s,const app_editor_buffer* b) {
    s->text.gap_start=b->gap_start;s->text.gap_end=b->gap_end;s->text.fault=b->fault;s->text.cache_size=0;
    memcpy(&s->cursor,&b->cursor,3*sizeof s->cursor);
    memcpy(&s->object,&b->object,4);
    s->undo=b->undo;strcpy(s->path,b->path);
    s->group=s->marked=0;s->repaint=1;s->slot^=1;
}
unsigned char app_editor_switch(app_editor_state* s) {
#ifdef APP_EDITOR_PORTABLE_SCRATCH
    /* Portable linked images may occupy the hardware's fixed scratch address. */
    app_editor_buffer previous;
#else
    /* Nonreentrant, no I/O: share flat scratch above the 81-byte render line. */
#define previous (*(app_editor_buffer*)(APP_OVERLAY_SCRATCH+96))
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
