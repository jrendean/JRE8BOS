#include "app_game_settings.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char packet[12],copy[12];
static app_game_settings base,layer,decoded;
#ifdef SETTINGS_Z80_TEST
volatile unsigned int settings_test_failure;
volatile unsigned char settings_test_finished;
void settings_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){settings_test_failure=__LINE__;settings_test_stop();}} while(0)
#endif
static void run(void) {
    unsigned char mask,i;char path[APP_GAME_SETTINGS_PATH_BYTES+1];
    app_game_settings_defaults(&base);assert(base.value[0]==1 && base.value[1]==5 && base.value[2]==5 && base.value[3]==1);
    assert(app_game_settings_valid(&base));layer=base;layer.value[0]=4;layer.value[1]=9;layer.value[3]=0;
    app_game_settings_merge(&base,&layer,9);assert(base.value[0]==4 && base.value[1]==5 && !base.value[3]);
    app_game_settings_encode(packet,&base,9);memcpy(copy,packet,12);
    assert(!memcmp(packet,"J8GS",4) && packet[4]==1 && packet[5]==12);
    assert(app_game_settings_decode(&decoded,&mask,packet,12) && mask==9 && !memcmp(&base,&decoded,sizeof base));
    for(i=0;i<12;++i) {memcpy(packet,copy,12);packet[i]^=1;assert(!app_game_settings_decode(&decoded,&mask,packet,12));}
    assert(!app_game_settings_decode(&decoded,&mask,copy,11));
    layer=base;layer.value[1]=0;assert(!app_game_settings_valid(&layer));
    layer=base;layer.value[2]=13;assert(!app_game_settings_valid(&layer));
    layer=base;layer.value[3]=2;assert(!app_game_settings_valid(&layer));
    assert(app_game_settings_path(path,0) && !strcmp(path,"A:/GAMES/J8GAME.CFG"));
    path[APP_GAME_SETTINGS_PATH_BYTES]='!';
    assert(app_game_settings_path(path,"brickrun") && !strcmp(path,"A:/GAMES/BRICKRUN.CFG"));
    assert(path[APP_GAME_SETTINGS_PATH_BYTES]=='!');
    assert(!app_game_settings_path(path,"J8GAME") && !app_game_settings_path(path,"j8game"));
    assert(!app_game_settings_path(path,"") && !app_game_settings_path(path,"TOOLONGID") && !app_game_settings_path(path,"../GAME"));
}
#ifdef SETTINGS_Z80_TEST
void system_main(void){run();settings_test_finished=1;settings_test_stop();}
#else
int main(void){run();puts("PASS: shared settings defaults, layers, serialization, corruption, bounds and paths");return 0;}
#endif
