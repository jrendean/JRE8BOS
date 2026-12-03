#include "games/brickrun/model.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static br_model m,copy;
#ifdef MODEL_Z80_TEST
volatile unsigned int model_test_failure;
volatile unsigned char model_test_finished;
void model_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { model_test_failure=__LINE__; model_test_stop(); } } while(0)
#endif
static void lone_brick(unsigned char hp) {
    memset(m.bricks,0,sizeof m.bricks);m.bricks[0]=hp;m.remaining=1;
    m.mode=BR_PLAY;m.x=26*16;m.y=36*16;m.dx=0;m.dy=40;
}
static void run(void) {
    unsigned int n; unsigned char i,event; uint16_t replay;
    br_new(&m);assert(m.mode==BR_SERVE && m.lives==3 && m.level==1 && m.remaining);
    br_move(&m,-32767);assert(m.paddle==32 && m.x==32*16);
    br_move(&m,32767);assert(m.paddle==288 && m.x==288*16);
    copy=m;assert(!br_tick(&m) && m.frames==copy.frames && m.y==copy.y);
    br_launch(&m);assert(m.mode==BR_PLAY && m.dy<0 && m.dx);
    m.x=11*16;m.y=150*16;m.dx=-40;m.dy=-32;
    event=br_tick(&m);
    assert(event&BR_BOUNCE);
    assert(m.dx>0);
    assert(m.x>=11*16);
    m.x=309*16;m.dx=40;assert(br_tick(&m)&BR_BOUNCE);assert(m.dx<0 && m.x<=309*16);
    m.y=27*16;m.dy=-40;assert(br_tick(&m)&BR_BOUNCE);assert(m.dy>0 && m.y>=27*16);
    br_move(&m,160);m.x=140*16;m.y=212*16;m.dx=0;m.dy=52;
    assert(br_tick(&m)&BR_BOUNCE);assert(m.dy<0 && m.dx<0 && m.mode==BR_PLAY);
    m.x=180*16;m.y=212*16;m.dx=0;m.dy=52;
    assert(br_tick(&m)&BR_BOUNCE);assert(m.dy<0 && m.dx>0);
    m.x=160*16;m.y=212*16;m.dx=0;m.dy=52;
    assert(br_tick(&m)&BR_BOUNCE);assert(m.dx && m.dy<0);
    lone_brick(2);event=br_tick(&m);assert(event&BR_HIT);
    assert(m.bricks[0]==1 && m.remaining==1 && m.dirty[0]==1 && m.dy<0);
    assert(m.score==10);br_tick(&m);assert(!m.dirty[0] && m.score==10);
    /* Sweep all designed levels through their last contact, then victory. */
    br_new(&m);
    for(i=1;i<=5;++i) {
        assert(m.level==i);lone_brick(1);event=br_tick(&m);
        assert((event&BR_HIT) && m.score==i*10);
        if(i<5) assert((event&BR_LEVEL) && m.mode==BR_SERVE && m.remaining);
        else assert((event&BR_END) && m.mode==BR_WON && !m.remaining);
    }
    br_new(&m);
    for(i=3;i;--i) {
        m.mode=BR_PLAY;m.x=32*16;m.y=243*16;m.dx=0;m.dy=52;br_move(&m,260);
        event=br_tick(&m);assert(event&BR_LIFE);assert(m.lives==i-1);
    }
    assert(m.mode==BR_LOST);assert(!br_tick(&m));
    /* Fixed input trace, with automatic serve only; deterministic state hash. */
    br_new(&m);
    for(n=0;n<5000;++n) {
        if(m.mode==BR_SERVE) br_launch(&m);
        br_move(&m,32+(int)((n*13U)%257U));br_tick(&m);
        assert(m.paddle>=32 && m.paddle<=288 && m.level>=1 && m.level<=5);
        assert(m.x>=11*16 && m.x<=309*16);
    }
    replay=br_hash(&m);
#ifndef MODEL_Z80_TEST
    printf("REPLAY %u\n",replay);
#endif
    assert(replay==20327); /* Recorded trace, also checked by both CPU compilers. */
}
#ifdef MODEL_Z80_TEST
void system_main(void) { run();model_test_finished=1;model_test_stop(); }
#else
int main(void) { run();puts("PASS: BRICKRUN model collisions, levels, lives and replay");return 0; }
#endif
