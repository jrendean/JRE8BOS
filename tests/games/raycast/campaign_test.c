#include "../../../src/apps/games/raycast/model.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
static rc_game game;
static rc_player player,temporary;
static uint8_t base[256],saved[256],seen[256],queue[256];
static uint16_t signatures[RC_LEVELS];
#ifdef CAMPAIGN_Z80_TEST
volatile unsigned int campaign_test_failure;
volatile unsigned char campaign_test_finished;
void campaign_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){campaign_test_failure=__LINE__;campaign_test_stop();}}while(0)
#endif
static uint8_t cell(int16_t x,int16_t y) {return (uint8_t)((y>>8)*16+(x>>8));}
static void flood(void) {
    unsigned int head=0,tail=0;
    uint8_t at,next,d;
    memset(seen,0,sizeof seen);at=cell(player.x,player.y);seen[at]=1;queue[tail++]=at;
    while(head<tail) {
        at=queue[head++];
        for(d=0;d<4;++d) {
            if(d==0) {if(!(at&15)) continue;next=at-1;}
            else if(d==1) {if((at&15)==15) continue;next=at+1;}
            else if(d==2) {if(at<16) continue;next=at-16;}
            else {if(at>=240) continue;next=at+16;}
            if(!seen[next] && !rc_map[next]) {seen[next]=1;assert(tail<256);queue[tail++]=next;}
        }
    }
}
static void run(void) {
    uint8_t level,i;
    unsigned int n,different;
    uint16_t signature;
    assert(sizeof(rc_game)==42 && offsetof(rc_game,level)==41);
    rc_game_new(&game,&player);memcpy(base,rc_map,sizeof base);
    for(level=0;level<RC_LEVELS;++level) {
        assert(game.level==level && rc_stage==level && game.health==100);
        assert(!game.key && !game.door_open && !game.pickups && !game.kills && !game.state);
        assert(!rc_cell(player.x,player.y) && rc_map[RC_DOOR_INDEX]==5 && rc_map[222]==4);
        signature=0;different=0;
        for(n=0;n<256;++n) {
            signature=(uint16_t)((signature<<3)|(signature>>13));signature^=rc_map[n];
            if(base[n]!=rc_map[n]) ++different;
            if(n<16 || n>=240 || !(n&15) || (n&15)==15) assert(rc_map[n]);
        }
        assert(different==(level?24:0));signatures[level]=signature;
        for(i=0;i<level;++i) assert(signatures[i]!=signature);
        flood();assert(seen[cell(rc_items[0].x,rc_items[0].y)]);
        assert(!seen[cell(game.enemies[1].x,game.enemies[1].y)]);
        game.door_open=1;rc_restore_level(&game);flood();
        assert(seen[13*16+13]);
        for(n=0;n<256;++n) if(!rc_map[n]) assert(seen[n]);
        for(i=0;i<RC_ENEMIES;++i) {assert(game.enemies[i].health==2);assert(!rc_cell(game.enemies[i].x,game.enemies[i].y));assert(seen[cell(game.enemies[i].x,game.enemies[i].y)]);}
        for(i=0;i<RC_ITEMS;++i) assert(seen[cell(rc_items[i].x,rc_items[i].y)]);
        /* Help can replace the engine; restore reconstructs this exact map. */
        memcpy(saved,rc_map,sizeof saved);rc_new(&temporary);rc_restore_level(&game);
        assert(rc_stage==level && !memcmp(saved,rc_map,sizeof saved));
        game.state=RC_LOST;game.health=0;rc_game_start(&game,&player);
        assert(game.level==level && game.health==100 && !game.state && !game.door_open);
        rc_game_start(&game,&player);assert(game.level==level);
        /* Victory still requires key, door, all kills and the exit location. */
        for(i=0;i<RC_ENEMIES;++i) game.enemies[i].health=0;
        player.x=player.y=3456;game.kills=RC_ENEMIES;
        assert(!(rc_game_tick(&game,&player,0,0)&8));game.key=1;
        assert(!(rc_game_tick(&game,&player,0,0)&8));game.door_open=1;
        assert(rc_game_tick(&game,&player,0,0)&8);
        rc_game_start(&game,&player);
    }
    assert(!game.level && !rc_stage && !memcmp(base,rc_map,sizeof base));
    game.level=255;game.state=RC_LOST;rc_game_start(&game,&player);assert(!game.level);
}
#ifdef CAMPAIGN_Z80_TEST
void system_main(void) {run();campaign_test_finished=1;campaign_test_stop();}
#else
int main(void) {run();puts("PASS: three distinct reachable zones, locked routes, retry, help restore and campaign wrap");return 0;}
#endif
