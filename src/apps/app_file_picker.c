#include "app_common.h"
#include "app_file_picker.h"
#ifndef APP_PICKER_AUX_ONLY
#define app_aux_overlay_load app_overlay_load
#endif
void* app_aux_overlay_load(const char*,unsigned char,unsigned int,const unsigned int*);
unsigned char app_file_picker(char* path,const char* pattern,unsigned char standalone) {
    const app_file_picker_api* api;
    api=(const app_file_picker_api*)app_aux_overlay_load("A:/OS/FPICK.OVL",APP_OVERLAY_FPICK,sizeof *api,0);
    if(!api) return APP_PICKER_ERROR;
    return api->select(path,pattern,standalone);
}
