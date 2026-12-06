#include "app_game_settings.h"
#include <string.h>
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
