#include "app_common.h"
#include "app_game_settings.h"
static unsigned char layer(const char* path,app_game_settings* settings,unsigned char* mask) {
    unsigned char handle,bytes[13],valid=0;unsigned int count;
    if(app_file_open_read(path,&handle)!=FAT_OK) return 0;
    if(app_file_read(handle,bytes,sizeof bytes,&count)==FAT_OK)
        valid=app_game_settings_decode(settings,mask,bytes,count);
    app_file_close(handle);return valid;
}
unsigned char app_game_settings_load(const char* game,app_game_settings* s,unsigned char* own_mask) {
    char path[APP_GAME_SETTINGS_PATH_BYTES];app_game_settings next;unsigned char mask;
    app_game_settings_defaults(s);*own_mask=0;
    app_game_settings_path(path,0);
    if(layer(path,&next,&mask)) {app_game_settings_merge(s,&next,mask);if(!game) *own_mask=mask;}
    if(game) {
        if(!app_game_settings_path(path,game)) return 0;
        if(layer(path,&next,&mask)) {app_game_settings_merge(s,&next,mask);*own_mask=mask;}
    }
    return 1;
}
