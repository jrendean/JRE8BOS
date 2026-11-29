#ifndef VI_H
#define VI_H
#include "app_text_buffer.h"
#include "app_overlay_cache.h"
#include "os.h"
#define VI_CAPACITY 32767U
#define VI_EDIT 0
#define VI_SAVE 1
#define VI_QUIT 2
typedef struct {
    app_text_buffer text;
    unsigned int cursor,top,left;
    unsigned char object,insert,dirty,quit_after_save,loaded,load_error;
    char path[OS_PATH_MAX],message[78],command[OS_PATH_MAX+8];
    unsigned char command_length,command_mode,pending_d;
    unsigned char file_buffer[512];
} vi_state;
typedef struct { app_overlay_cache_api cache; unsigned char (*run)(vi_state*); } vi_api;
unsigned char vi_key(vi_state*,int);
unsigned int vi_line_start(vi_state*,unsigned int);
unsigned int vi_line_end(vi_state*,unsigned int);
#endif
