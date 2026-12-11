#include "model.h"
#include <string.h>
/* Original sentinel arena. A finite, deterministic simulation owns no devices.
 * All products promote before multiplying on the 16-bit guest compilers. */
static const int16_t spawn[RC_ENEMIES][2]={
    {7*256+128,10*256+128},{3*256+128,4*256+128},
    {12*256+128,4*256+128},{2*256+128,7*256+128},
    {12*256+128,7*256+128}
};
const rc_item rc_items[RC_ITEMS]={
    {6*256+128,12*256+128,RC_KEY},
    {11*256+128,12*256+128,RC_MEDKIT},
    {7*256+128,3*256+128,RC_MEDKIT}
};
#ifndef RC_PROJECT_NATIVE
void rc_project(const rc_player* p,int16_t x,int16_t y,int16_t* depth,int16_t* lateral) {
    int16_t dx=x-p->x,dy=y-p->y;
    int16_t cosine=rc_sin((uint8_t)(p->angle+32)),sine=rc_sin(p->angle);
    *depth=rc_q8((int32_t)dx*cosine+(int32_t)dy*sine);
    *lateral=rc_q8((int32_t)dy*cosine-(int32_t)dx*sine);
}
#endif
void rc_game_new(rc_game* g,rc_player* p) {
    uint8_t i;
    memset(g,0,sizeof *g);rc_new(p);g->health=100;
    for(i=0;i<RC_ENEMIES;++i) {g->enemies[i].x=spawn[i][0];g->enemies[i].y=spawn[i][1];g->enemies[i].health=2;}
}
void rc_game_start(rc_game* g,rc_player* p) {
    uint8_t level=g->level;
    if(level>=RC_LEVELS) level=0;
    if(g->state==RC_WON) {if(++level==RC_LEVELS) level=0;}
    rc_game_new(g,p);g->level=level;
    if(level) rc_restore_level(g);
}
static uint8_t sight(const rc_player* p,const rc_enemy* e,int16_t distance) {
    (void)distance;
    return rc_visible(p,e->x,e->y);
}
uint8_t rc_game_tick(rc_game* g,const rc_player* p,uint8_t fire,uint8_t use) {
    uint8_t i,target=255;
    /* Separate booleans avoid the installed Z80 optimizer's discarded local
     * compound-OR stores (including volatile). Combine only at the return.
     * Fixtures check shot, hit, hurt and victory independently. */
    uint8_t shot=0,hit=0,hurt=0;
    uint8_t opened=0,locked=0,pickup=0;
    int16_t depth,lateral,nearest=32767,dx,dy,distance,step;
    rc_enemy* e;
    if(g->state) return 0;
    ++g->ticks;
    if(g->cooldown) --g->cooldown;
    if(g->flash) --g->flash;
    if(g->hurt) --g->hurt;
    if(g->hit_flash) --g->hit_flash;
    if(g->notice) --g->notice;
    for(i=0;i<RC_ITEMS;++i) {
        if(g->pickups&(1<<i)) continue;
        dx=p->x-rc_items[i].x;dy=p->y-rc_items[i].y;
        if(dx<=-112 || dx>=112 || dy<=-112 || dy>=112) continue;
        if(rc_items[i].kind==RC_KEY) {g->key=1;pickup=32;g->message=RC_NOTE_KEY;}
        else {
            if(g->health==100) continue;
            g->health=g->health>75?100:g->health+25;pickup=64;g->message=RC_NOTE_HEALTH;
        }
        g->pickups=(uint8_t)(g->pickups+(1<<i));g->notice=30;
    }
    if(use && !g->door_open) {
        dx=p->x-(RC_DOOR_X*256+128);dy=p->y-(RC_DOOR_Y*256+128);
        if(dx>-384 && dx<384 && dy>-384 && dy<384) {
            if(g->key) {g->door_open=1;rc_map[RC_DOOR_INDEX]=0;opened=1;g->message=RC_NOTE_OPEN;}
            else {locked=1;g->message=RC_NOTE_LOCKED;}
            g->notice=30;
        }
    }
    if(fire && !g->cooldown) {
        shot=1;g->cooldown=3;g->flash=2;
        for(i=0;i<RC_ENEMIES;++i) {
            e=&g->enemies[i];if(!e->health) continue;
            rc_project(p,e->x,e->y,&depth,&lateral);
            if(depth>0 && depth<nearest && lateral>-96 && lateral<96 && sight(p,e,depth)) {nearest=depth;target=i;}
        }
        if(target!=255) {hit=1;g->hit_target=target;g->hit_flash=3;if(!--g->enemies[target].health) ++g->kills;}
    }
    for(i=0;i<RC_ENEMIES;++i) {
        e=&g->enemies[i];if(!e->health) continue;
        if(g->hit_flash>1 && g->hit_target==i) continue;
        dx=e->x-p->x;dy=e->y-p->y;
        if(dx<0) dx=-dx;if(dy<0) dy=-dy;
        distance=dx>dy?dx:dy;
        if(distance>1792 || !sight(p,e,distance)) continue;
        if(distance<176) {
            if(!(g->ticks&7)) {g->health=g->health>10?g->health-10:0;g->hurt=3;g->attacker=i;hurt=1;}
        } else if(!(g->ticks&1)) {
            step=e->x==p->x?0:e->x>p->x?-12:12;
            if(!rc_cell(e->x+step*4,e->y)) e->x+=step;
            step=e->y==p->y?0:e->y>p->y?-12:12;
            if(!rc_cell(e->x,e->y+step*4)) e->y+=step;
        }
    }
    if(!g->health) g->state=RC_LOST;
    if(g->key && g->door_open && g->kills==RC_ENEMIES && p->x>=13*256 && p->y>=13*256) {g->state=RC_WON;return (uint8_t)(shot+hit*2+hurt*4+8+locked*16+pickup+opened*128);}
    return (uint8_t)(shot+hit*2+hurt*4+locked*16+pickup+opened*128);
}
