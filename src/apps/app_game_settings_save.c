#include "app_game_settings.h"
#include "app_settings.h"
/* Optional version-1 facade uses the same writer as generic settings. */
unsigned char app_game_settings_save(const char* game,const app_game_settings* settings,unsigned char mask) {
    char path[APP_GAME_SETTINGS_PATH_BYTES];static unsigned char packet[APP_GAME_SETTINGS_BYTES];
    if(mask>15 || !app_game_settings_valid(settings) || !app_game_settings_path(path,game)) return 0;
    app_game_settings_encode(packet,settings,mask);
    return app_settings_write(path,packet,sizeof packet);
}
