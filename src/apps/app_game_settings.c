#include "app_game_settings.h"
#include <string.h>
void app_game_settings_defaults(app_game_settings* s) {s->value[0]=1;s->value[1]=s->value[2]=5;s->value[3]=1;}
unsigned char app_game_settings_valid(const app_game_settings* s) {
    return s && s->value[0]>=1 && s->value[0]<=4 && s->value[1]>=1 && s->value[1]<=12 &&
        s->value[2]>=1 && s->value[2]<=12 && s->value[3]<=1;
}
void app_game_settings_merge(app_game_settings* base,const app_game_settings* layer,unsigned char mask) {
    unsigned char i;for(i=0;i<4;++i) if(mask&(1<<i)) base->value[i]=layer->value[i];
}
unsigned char app_game_settings_decode(app_game_settings* s,unsigned char* mask,const unsigned char* bytes,unsigned int length) {
    unsigned char i,check=0;app_game_settings next;
    if(length!=APP_GAME_SETTINGS_BYTES || memcmp(bytes,"J8GS",4) || bytes[4]!=1 || bytes[5]!=12 || bytes[6]>15) return 0;
    for(i=0;i<12;++i) check^=bytes[i];if(check) return 0;
    memcpy(next.value,bytes+7,4);if(!app_game_settings_valid(&next)) return 0;
    *s=next;*mask=bytes[6];return 1;
}
void app_game_settings_encode(unsigned char* bytes,const app_game_settings* s,unsigned char mask) {
    unsigned char i,check=0;
    memcpy(bytes,"J8GS",4);bytes[4]=1;bytes[5]=12;bytes[6]=mask;
    memcpy(bytes+7,s->value,4);for(i=0;i<11;++i) check^=bytes[i];bytes[11]=check;
}
unsigned char app_game_settings_path(char* path,const char* game) {
    unsigned char i=0,c,shared=(unsigned char)(game==0);
    memcpy(path,"A:/GAMES/",9);
    if(!game) game="J8GAME";

    while((c=(unsigned char)game[i])!=0) {
        if(i==8) return 0;if(c>='a' && c<='z') c-=32;
        if(!((c>='A' && c<='Z') || (c>='0' && c<='9') || c=='_' || c=='-')) return 0;
        path[9+i++]=(char)c;
    }
    if(!i || (!shared && i==6 && !memcmp(path+9,"J8GAME",6))) return 0;
    memcpy(path+9+i,".CFG",5);return 1;
}
