#include "app_common.h"
#include "app_settings.h"
#include "app_overlay.h"
#include "app_file_overlay.h"
#include <string.h>
static const unsigned char* packet;
static unsigned char packet_length;
static fat_status_t source(void* context,unsigned int at,unsigned char* data,unsigned int n) {
    (void)context;
    if(at>packet_length || n>packet_length-at) return FAT_ERR_READ;
    memcpy(data,packet+at,n);return FAT_OK;
}
unsigned char app_settings_write(const char* path,const unsigned char* data,unsigned char length) {
    const app_file_overlay_api* writer;
    if(!length || length>APP_SETTINGS_PACKET_BYTES) return 0;
    packet=data;packet_length=length;
    writer=(const app_file_overlay_api*)app_overlay_load("A:/OS/FWRITE.OVL",APP_OVERLAY_FWRITE,sizeof *writer,0);
    return writer && writer->replace_source(path,source,0,length)==FAT_OK;
}
