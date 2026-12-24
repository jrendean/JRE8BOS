#include "../../../src/apps/games/raycast/model.h"
#include "../../../src/apps/games/raycast/rays.h"
#include <assert.h>
#include <stdio.h>
static rc_player p;
static rc_hit hit;
static rc_hit reference;
static rc_game game;
void rc_ray_reference(const rc_player*,uint8_t,rc_hit*);
void rc_cast_reference(const rc_player*,int16_t,int16_t,rc_hit*);
int16_t rc_sin_reference(uint8_t);
static const int16_t directions[]={0,1,-1,2,-2,3,-3,127,-127,255,-255,256,-256,414,-414};
#ifdef RC_Z80_TEST
volatile unsigned int rc_test_failure;
volatile unsigned char rc_test_finished;
void rc_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){rc_test_failure=__LINE__;rc_test_stop();}}while(0)
#endif
#if defined(RC_FRACTION_TEST) && defined(_Z80)
#include "fraction_cases.h"
#endif
static void run(void) {
    unsigned int i;
    unsigned char a,c;
    uint8_t j,k;
#if defined(RC_FRACTION_TEST) && defined(_Z80)
    fraction_cases();
#endif
    rc_new(&p);assert(p.x==1920 && p.y==3200 && p.angle==96);
    for(i=0;i<128;++i) assert(rc_sin((uint8_t)i)==rc_sin_reference((uint8_t)i));
    assert(rc_q8(-65535L)==-255 && rc_q8(-257L)==-1 && rc_q8(-255L)==0 && rc_q8(65535L)==255);
    assert(!rc_cell(p.x,p.y));
    assert(rc_cell(-1,256)==1 && rc_cell(4096,256)==1);
    for(i=0;i<256;++i) assert(rc_cell((int16_t)((i&15)*256+128),(int16_t)((i>>4)*256+128))==rc_map[i]);
    /* Known one-cell boundary distance and material, independent of rendering. */
    p.x=384;p.y=384;
    rc_cast(&p,-256,0,&hit);assert(hit.material==1 && !hit.side && hit.distance>=126 && hit.distance<=128);
    rc_cast(&p,0,-256,&hit);assert(hit.material==1 && hit.side && hit.distance>=126 && hit.distance<=128);
    rc_cast(&p,256,0,&hit);assert(hit.material==1 && hit.distance>3000);
    rc_cast(&p,0,0,&hit);assert(hit.distance==32767 && hit.material==1);
    rc_cast(&p,256,256,&hit);assert(hit.material==2 && hit.distance>=126 && hit.distance<=128);
    /* Direct fused-cast setup boundaries: tiny/zero axes, both signs,
     * frac=0/1/255, ties, and raw-t texture before the distance clamp. */
    for(k=0;k<3;++k) {
        p.x=7*256+(k==2?255:k);p.y=12*256+(k==2?255:k);
        for(i=0;i<15;++i) for(j=0;j<15;++j) {
            rc_cast(&p,directions[i],directions[j],&hit);
            rc_cast_reference(&p,directions[i],directions[j],&reference);
            assert(hit.distance==reference.distance && hit.material==reference.material && hit.side==reference.side && hit.texture==reference.texture);
        }
    }
    for(a=0;a<128;++a) {
        rc_new(&p);p.angle=a;
        for(c=0;c<RC_RAYS;++c) {
            rc_ray(&p,c,&hit);
            rc_ray_reference(&p,c,&reference);
            assert(hit.distance==reference.distance && hit.material==reference.material && hit.side==reference.side && hit.texture==reference.texture);
            assert(hit.distance>=16 && hit.distance<8192);
            assert(hit.material>=1 && hit.material<=5 && hit.texture<16 && hit.side<=1);
        }
        for(i=0;i<128;++i) {
            rc_move(&p,1,0);assert(!rc_cell(p.x,p.y));
            assert(!rc_cell(p.x-40,p.y-40) && !rc_cell(p.x+40,p.y+40));
        }
    }
    /* Cover different rooms, subcell fractions, edge-adjacent starts and both
     * security-door states, rather than measuring only the initial camera. */
    for(i=0;i<256;++i) {
        if(rc_map[i]) continue;
        p.x=(int16_t)((i&15)*256+((i*29+41)&255));
        p.y=(int16_t)((i>>4)*256+((i*53+19)&255));p.angle=(unsigned char)(i&127);
        rc_map[RC_DOOR_INDEX]=(i&1)?0:5;
        for(c=0;c<RC_RAYS;c+=11) {
            rc_ray(&p,c,&hit);rc_ray_reference(&p,c,&reference);
            assert(hit.distance==reference.distance && hit.material==reference.material && hit.side==reference.side && hit.texture==reference.texture);
        }
    }
    /* Reuse each angle/column at changed poses and map contents. Warm terms
     * must never retain distances, textures, position fractions or doors. */
    for(a=0;a<128;a+=7) {
        p.angle=a;
        for(k=0;k<6;++k) {
            p.x=7*256+17+k*31;p.y=12*256+255-k*29;
            rc_map[RC_DOOR_INDEX]=k&1?0:5;
            for(c=0;c<80;c+=7) {
                rc_ray(&p,c,&hit);rc_ray_reference(&p,c,&reference);
                assert(!rc_ray_cached);
                assert(hit.distance==reference.distance && hit.material==reference.material && hit.side==reference.side && hit.texture==reference.texture);
            }
            rc_cast(&p,-255,127,&hit);rc_cast_reference(&p,-255,127,&reference);
            assert(hit.distance==reference.distance && hit.material==reference.material && hit.side==reference.side && hit.texture==reference.texture);
        }
    }
    rc_new(&p);rc_move(&p,1,0);assert(p.x==1920 && p.y==3168);
    p.x=384;p.y=300;p.angle=96;
    for(i=0;i<30;++i) rc_move(&p,1,0);
    assert(p.y>=296 && p.y<=328); /* Player radius cannot enter north wall. */
    p.angle=0;rc_move(&p,0,-1);assert(p.angle==127);rc_move(&p,0,1);assert(!p.angle);
    rc_new(&p);p.angle=97;rc_walk(&p,1,0,1);assert(p.x==1921 && p.y==3169);
    rc_new(&p);p.angle=95;rc_walk(&p,1,0,1);assert(p.x==1919 && p.y==3169);
    rc_game_new(&game,&p);assert(game.health==100 && !game.kills && !game.state);
    for(i=0;i<RC_ENEMIES;++i) assert(!rc_cell(game.enemies[i].x,game.enemies[i].y) && game.enemies[i].health==2);
    /* Close aligned sentinel: two shots with a three-tick cooldown. */
    for(i=1;i<RC_ENEMIES;++i) game.enemies[i].health=0;
    game.enemies[0].x=p.x;game.enemies[0].y=p.y-256;
    assert((rc_game_tick(&game,&p,1,0)&3)==3 && game.enemies[0].health==1);
    assert(game.hit_flash==3 && game.hit_target==0);
    i=(unsigned int)game.enemies[0].y;
    assert(!rc_game_tick(&game,&p,1,0) && game.enemies[0].health==1);
    assert(game.hit_flash==2 && (unsigned int)game.enemies[0].y==i);
    rc_game_tick(&game,&p,0,0);
    assert((rc_game_tick(&game,&p,1,0)&3)==3 && !game.enemies[0].health && game.kills==1);
    /* A sentinel behind a solid wall cannot be shot through it. */
    rc_game_new(&game,&p);for(i=1;i<RC_ENEMIES;++i) game.enemies[i].health=0;
    p.x=896;p.y=896;p.angle=96;game.enemies[0].x=896;game.enemies[0].y=384;
    assert(rc_game_tick(&game,&p,1,0)==1 && game.enemies[0].health==2);
    /* Touching enemies eventually kill; terminal states freeze simulation. */
    game.enemies[0].x=p.x;game.enemies[0].y=p.y;
    game.ticks=7;assert(rc_game_tick(&game,&p,0,0)&4);assert(game.health==90 && game.attacker==0);
    for(i=0;i<100;++i) rc_game_tick(&game,&p,0,0);
    assert(game.state==RC_LOST && !game.health);i=game.ticks;
    assert(!rc_game_tick(&game,&p,1,0) && game.ticks==i);
    rc_game_new(&game,&p);for(i=0;i<RC_ENEMIES;++i) game.enemies[i].health=0;
    p.x=3456;p.y=3456;game.kills=4;rc_game_tick(&game,&p,0,0);assert(!game.state);
    game.key=game.door_open=1;game.kills=5;
    assert(rc_game_tick(&game,&p,0,0)&8);
    assert(game.state==RC_WON);
    /* The full route requires a key and an opened security door. */
    rc_game_new(&game,&p);p.x=RC_DOOR_X*256+128;p.y=(RC_DOOR_Y+1)*256+128;
    assert(rc_map[RC_DOOR_INDEX]==5 && rc_cell(RC_DOOR_X*256+128,RC_DOOR_Y*256+128)==5);
    assert(rc_game_tick(&game,&p,0,1)&16);assert(!game.door_open && game.message==RC_NOTE_LOCKED);
    p.x=rc_items[0].x;p.y=rc_items[0].y;
    assert(rc_game_tick(&game,&p,0,0)&32);assert(game.key && (game.pickups&1));
    assert(!(rc_game_tick(&game,&p,0,0)&32));
    p.x=RC_DOOR_X*256+128;p.y=(RC_DOOR_Y+1)*256+128;
    assert(rc_game_tick(&game,&p,0,1)&128);assert(game.door_open && !rc_map[RC_DOOR_INDEX]);
    assert(rc_visible(&p,p.x,(RC_DOOR_Y-1)*256+128));
    p.x=rc_items[1].x;p.y=rc_items[1].y;game.health=70;
    assert(rc_game_tick(&game,&p,0,0)&64);assert(game.health==95 && (game.pickups&2));
    p.x=rc_items[2].x;p.y=rc_items[2].y;game.health=100;
    rc_game_tick(&game,&p,0,0);assert(!(game.pickups&4));game.health=90;
    assert(rc_game_tick(&game,&p,0,0)&64);assert(game.health==100 && (game.pickups&4));
    rc_game_new(&game,&p);assert(!game.key && !game.door_open && !game.pickups && rc_map[RC_DOOR_INDEX]==5);
    p.x=3456;p.y=3456;for(i=0;i<RC_ENEMIES;++i) game.enemies[i].health=0;
    game.kills=5;rc_game_tick(&game,&p,0,0);assert(!game.state);
    game.key=1;rc_game_tick(&game,&p,0,0);assert(!game.state);game.door_open=1;
    assert(rc_game_tick(&game,&p,0,0)&8);
    rc_new(&p);rc_walk(&p,0,-1,1);assert(p.x==1888 && p.y==3200);
    rc_walk(&p,0,1,1);assert(p.x==1920 && p.y==3200);
    rc_walk(&p,1,1,1);assert(p.x>1920 && p.x<=1952 && p.y<3200 && p.y>=3168);
    rc_game_new(&game,&p);
    game.enemies[0].x=p.x;game.enemies[0].y=p.y-128;assert(rc_damage_direction(&p,&game.enemies[0])==0);
    game.enemies[0].x=p.x+128;game.enemies[0].y=p.y;assert(rc_damage_direction(&p,&game.enemies[0])==1);
    game.enemies[0].x=p.x;game.enemies[0].y=p.y+128;assert(rc_damage_direction(&p,&game.enemies[0])==2);
    game.enemies[0].x=p.x-128;game.enemies[0].y=p.y;assert(rc_damage_direction(&p,&game.enemies[0])==3);
    p.angle=32;assert(rc_damage_direction(&p,&game.enemies[0])==1);
    for(i=64;i<4096;i+=137) {
        assert(rc_ratio64((int16_t)(i/3),i)==(int8_t)(((unsigned long)(i/3)*64)/i));
        assert(rc_ratio64(-(int16_t)(i/3),i)==-(int8_t)(((unsigned long)(i/3)*64)/i));
    }
}
#ifdef RC_Z80_TEST
void system_main(void) {
#else
int main(void) {
#endif
    run();
#ifdef RC_Z80_TEST
    rc_test_finished=1;rc_test_stop();
#else
    puts("PASS: raycast map, DDA all orientations, collision and turn wrap");
#endif
#ifndef RC_Z80_TEST
    return 0;
#endif
}
