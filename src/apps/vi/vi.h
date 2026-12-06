#ifndef VI_H
#define VI_H
#include "app_editor.h"
#define VI_CAPACITY APP_EDITOR_CAPACITY
#define VI_EDIT APP_EDITOR_EDIT
#define VI_SAVE APP_EDITOR_SAVE
#define VI_QUIT APP_EDITOR_QUIT
#define VI_OPEN APP_EDITOR_OPEN
#define VI_CLOSE APP_EDITOR_CLOSE
#define VI_LOAD_FAILED APP_EDITOR_LOAD_FAILED
typedef app_editor_state vi_state;
typedef app_editor_api vi_api;
#define vi_line_start app_editor_line_start
#define vi_line_end app_editor_line_end
unsigned char vi_key(vi_state*,int);
#endif
