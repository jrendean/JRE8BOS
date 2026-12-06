#include "app_game_settings.h"
#include "app_game_profiles.h"
#include <string.h>
/* Compact source-compatible byte facade. Share the wire parser and file I/O,
 * but omit general 16-bit schema merging from this space-constrained game.
 * Defaults/bounds are generated from the same canonical shared definitions. */
static unsigned char layer(const char* path,app_game_settings* settings,unsigned char* mask) {
    static unsigned char bytes[APP_SETTINGS_PACKET_BYTES+1],count,i,id,selected;
    static unsigned int value;static app_game_settings next;
    selected=0;
    if(!app_settings_packet_open(bytes,app_settings_read(path,bytes,sizeof bytes),&count)) return 0;
    next=*settings;
    for(i=0;i<count;++i) {
        value=app_settings_packet_get(bytes,i,&id);
        if(id && id<=4) {
            if(value>255) return 0;
            next.value[id-1]=(unsigned char)value;selected|=(unsigned char)(1<<(id-1));
        }
    }
    if(!APP_GAME_SHARED_VALID(&next)) return 0;
    *settings=next;*mask=selected;return 1;
}
unsigned char app_game_settings_load(const char* game,app_game_settings* settings,unsigned char* own_mask) {
    static const unsigned char defaults[4]=APP_GAME_DEFAULT_VALUES;
    char path[APP_GAME_SETTINGS_PATH_BYTES];unsigned char mask=0;
    if(!app_game_settings_path(path,game)) return 0;
    memcpy(settings->value,defaults,4);*own_mask=0;
    app_game_settings_path(path,0);
    if(layer(path,settings,&mask) && !game) *own_mask=mask;
    if(game) {app_game_settings_path(path,game);layer(path,settings,own_mask);}
    return 1;
}
