#include "app_game_settings.h"
#include <string.h>
/* Optional source-compatible version-1 codec. New applications link only the
 * generic packet reader; common defaults/bounds still come from one profile. */
#include "app_game_profiles.h"
void app_game_settings_defaults(app_game_settings* s) {
    static const unsigned char defaults[4]=APP_GAME_DEFAULT_VALUES;
    memcpy(s->value,defaults,4);
}
unsigned char app_game_settings_valid(const app_game_settings* s) {return s && APP_GAME_SHARED_VALID(s);}
void app_game_settings_merge(app_game_settings* base,const app_game_settings* layer,unsigned char mask) {
    unsigned char i;for(i=0;i<4;++i) if(mask&(1<<i)) base->value[i]=layer->value[i];
}
unsigned char app_game_settings_decode(app_game_settings* s,unsigned char* mask,const unsigned char* bytes,unsigned int length) {
    unsigned char count;
    if(length!=APP_GAME_SETTINGS_BYTES || bytes[4]!=1 || !app_settings_packet_open(bytes,length,&count)) return 0;
    memcpy(s->value,bytes+7,4);*mask=bytes[6];return 1;
}
void app_game_settings_encode(unsigned char* bytes,const app_game_settings* s,unsigned char mask) {
    unsigned char i,check=0;
    memcpy(bytes,"J8GS",4);bytes[4]=1;bytes[5]=12;bytes[6]=mask;
    memcpy(bytes+7,s->value,4);for(i=0;i<11;++i) check^=bytes[i];bytes[11]=check;
}
