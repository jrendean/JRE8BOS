#ifndef APP_FILE_PICKER_H
#define APP_FILE_PICKER_H
#include "os.h"
/* One synchronous, read-only app-side dialog. No CWD change or retained dir
 * handle. Input path is a starting directory; output is an absolute filename
 * only on SELECTED. Cancel/error leave the caller's buffer unchanged. */
#define APP_PICKER_CANCELLED 0
#define APP_PICKER_SELECTED 1
#define APP_PICKER_ERROR 2
#define APP_PICKER_EMBEDDED 0
#define APP_PICKER_STANDALONE 1
#define APP_PICKER_PLAIN 2
#define APP_PICKER_ROWS 12
#define APP_PICKER_BASE 0x1000U
#define APP_PICKER_LIMIT 0x2600U
#define APP_OVERLAY_FPICK 13
typedef struct {
    unsigned char (*select)(char* path,const char* pattern,unsigned char standalone);
} app_file_picker_api;
unsigned char app_file_picker(char* path,const char* pattern,unsigned char standalone);

typedef struct {char name[FAT_MAX_FILENAME];unsigned char directory;} app_picker_entry;
typedef struct {
    char directory[OS_PATH_MAX],pattern[FAT_MAX_FILENAME];
    app_picker_entry entries[APP_PICKER_ROWS];
    unsigned int offset;
    unsigned char count,selected,more,all;
    fat_status_t error;
} app_picker_model;
unsigned char app_picker_start(app_picker_model*,const char*,const char*);
unsigned char app_picker_page(app_picker_model*);
unsigned char app_picker_parent(app_picker_model*);
/* 0=error/unchanged, 1=entered directory, 2=selected file. */
unsigned char app_picker_enter(app_picker_model*,char*);
#endif
