#include "app_common.h"
#include "app_game_settings.h"
#include "app_overlay.h"
#include "app_file_overlay.h"
#include <string.h>
static unsigned char packet[APP_GAME_SETTINGS_BYTES];
static fat_status_t settings_source(void* context,unsigned int offset,unsigned char* data,unsigned int length) {
    (void)context;
    if(offset>sizeof packet || length>sizeof packet-offset) return FAT_ERR_READ;
    memcpy(data,packet+offset,length);return FAT_OK;
}
unsigned char app_game_settings_save(const char* game,const app_game_settings* settings,unsigned char mask) {
    char path[APP_GAME_SETTINGS_PATH_BYTES];const app_file_overlay_api* writer;
    if(mask>15 || !app_game_settings_valid(settings) || !app_game_settings_path(path,game)) return 0;
    app_game_settings_encode(packet,settings,mask);
    writer=(const app_file_overlay_api*)app_overlay_load("A:/OS/FWRITE.OVL",APP_OVERLAY_FWRITE,sizeof(app_file_overlay_api),0);
    if(!writer) return 0;
    return writer->replace_source(path,settings_source,0,sizeof packet)==FAT_OK;
}
