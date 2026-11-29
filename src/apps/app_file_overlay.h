#ifndef APP_FILE_OVERLAY_H
#define APP_FILE_OVERLAY_H
#include "fat_read.h"
typedef struct {
    fat_status_t (*replace_source)(const char*,fat_file_source_fn,void*,unsigned int);
    /* Last argument supplies at least 64 bytes of fixed, nonbanked workspace. */
    fat_status_t (*replace_object)(const char*,unsigned char,unsigned int,unsigned char*);
} app_file_overlay_api;
#endif
