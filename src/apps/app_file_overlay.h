#ifndef APP_FILE_OVERLAY_H
#define APP_FILE_OVERLAY_H
#include "fat_read.h"
typedef struct {
    fat_status_t (*replace_source)(const char*,fat_file_source_fn,void*,unsigned int);
} app_file_overlay_api;
#endif
