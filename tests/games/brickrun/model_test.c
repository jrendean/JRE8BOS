#include "../../../src/apps/games/brickrun/model.h"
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
    /* Maximum-speed top contacts at every grid cell: one damage/dirty bit,
     * then separation. Other cells are empty, so rows cannot mask a miss. */
    for(i=0;i<BR_CELLS;++i) {
        br_new(&m);memset(m.bricks,0,sizeof m.bricks);m.bricks[i]=2;m.remaining=1;m.mode=BR_PLAY;
        m.x=(int16_t)((BR_BRICK_X+(i%BR_COLS)*BR_BRICK_DX+BR_BRICK_W/2)*16);
        m.y=(int16_t)((BR_BRICK_Y+(i/BR_COLS)*BR_BRICK_DY-BR_RADIUS-1)*16);m.dx=0;m.dy=52;
        assert(br_tick(&m)&BR_HIT);assert(m.bricks[i]==1 && m.score==10 && m.dy<0);
        for(n=0;n<5;++n) assert(m.dirty[n]==(n==(i>>3)?1<<(i&7):0));
        assert(!(br_tick(&m)&BR_HIT) && m.score==10);
    }
    /* Both side normals, including maximum horizontal speed. */
    for(i=0;i<2;++i) {
        br_new(&m);memset(m.bricks,0,sizeof m.bricks);m.bricks[1]=2;m.remaining=1;m.mode=BR_PLAY;
        m.x=(i?86:42)*16;m.y=45*16;m.dx=i?-40:40;m.dy=0;
        assert(br_tick(&m)&BR_HIT);assert(m.bricks[1]==1 && m.score==10 && (i?m.dx>0:m.dx<0));
    }
    /* Narrow adjacent-brick gap still produces one top contact at full speed. */
    br_new(&m);memset(m.bricks,0,sizeof m.bricks);m.bricks[0]=m.bricks[1]=3;m.remaining=2;
    m.mode=BR_PLAY;m.x=45*16;m.y=36*16;m.dx=0;m.dy=52;
    assert(br_tick(&m)&BR_HIT);assert(m.score==10 && m.bricks[0]==2 && m.bricks[1]==3 && m.dy<0);
    /* Simultaneous wall/top normals and exact paddle overlap limits. */
    br_new(&m);m.mode=BR_PLAY;m.x=11*16;m.y=27*16;m.dx=-40;m.dy=-52;
    assert(br_tick(&m)&BR_BOUNCE);assert(m.dx>0 && m.dy>0 && !m.score);
    for(i=0;i<4;++i) {
        br_new(&m);m.mode=BR_PLAY;m.y=212*16;m.dy=52;m.dx=0;
        m.x=(i==0?133:i==1?132:i==2?186:187)*16;
        event=br_tick(&m);assert((event&BR_BOUNCE)==((i==0 || i==2)?BR_BOUNCE:0));
    }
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
