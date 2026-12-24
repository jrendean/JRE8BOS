#ifndef EDIT_H
#define EDIT_H
#include "app_editor.h"
unsigned char edit_key(app_editor_state*,int);
void edit_paint(app_editor_state*);
typedef void (*edit_panel_fn)(unsigned char,unsigned char,unsigned char,const char*,unsigned char,unsigned char);
typedef void (*edit_cursor_fn)(unsigned char,unsigned char);
typedef struct {
    void (*paint)(app_editor_state*,edit_panel_fn,edit_cursor_fn);
    int (*key)(app_editor_state*,int);
} edit_dialog_api;
#endif
