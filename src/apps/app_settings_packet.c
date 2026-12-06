#include "app_settings.h"
#include "app_game_settings.h"
#include "app_game_profiles.h"
#include <string.h>
static unsigned int word(const unsigned char* p) {return (unsigned int)p[0]|((unsigned int)p[1]<<8);}
unsigned char app_settings_packet_open(const unsigned char* p,unsigned int length,unsigned char* count) {
    unsigned char i,j,id,check=0;app_game_settings legacy;
    if(length<9 || length>APP_SETTINGS_PACKET_BYTES || memcmp(p,"J8GS",4) || p[5]!=length) return 0;
    for(i=0;i<length;++i) check^=p[i];if(check) return 0;
    if(p[4]==1) {
        if(length!=12 || p[6]>15) return 0;
        memcpy(legacy.value,p+7,4);if(!APP_GAME_SHARED_VALID(&legacy)) return 0;
        *count=4;return 1;
    }
    if(p[4]!=2 || !p[6] || p[7]>APP_SETTINGS_MAX || length!=9+3*p[7]) return 0;
    for(i=0;i<p[7];++i) {
        id=p[(unsigned char)(8+3*i)];
        if(!id || (id>4 && id<16)) return 0;
        for(j=0;j<i;++j) if(id==p[(unsigned char)(8+3*j)]) return 0;
    }
    *count=p[7];return 1;
}
unsigned int app_settings_packet_get(const unsigned char* p,unsigned char index,unsigned char* id) {
    if(p[4]==1) {*id=(p[6]&(1<<index))?index+1:0;return p[7+index];}
    p+=(unsigned char)(8+3*index);*id=p[0];return word(p+1);
}
