/* Long gameplay exploration with both production compiler backends; edge fixtures
 * remain independent gates. Uses real movement bounds, never deletes bricks. */
#include "../../../src/apps/games/brickrun/model.h"
#include <assert.h>
#include <stdio.h>
#ifdef STRESS_Z80_TEST
volatile unsigned int stress_test_failure;
volatile unsigned char stress_test_finished;
void stress_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){stress_test_failure=__LINE__;stress_test_stop();}} while(0)
#endif
static void run(void) {
    br_model m;unsigned long frames=0;unsigned int i,hits=0,count;int target,delta;
    br_new(&m);
    while(m.mode!=BR_WON && m.mode!=BR_LOST && frames<300000UL) {
        target=m.x/16+((int)((m.frames/64)%5)-2)*6;
        delta=target-m.paddle;if(delta>8) delta=8;if(delta< -8) delta=-8;
        br_move(&m,m.paddle+delta);if(m.mode==BR_SERVE) br_launch(&m);
        if(br_tick(&m)&BR_HIT) ++hits;
        count=0;for(i=0;i<BR_CELLS;++i) if(m.bricks[i]) ++count;
        assert(m.remaining==count && m.paddle>=32 && m.paddle<=288);
        assert(m.x>=11*16 && m.x<=309*16 && m.level>=1 && m.level<=5);
        ++frames;
    }
#ifndef STRESS_Z80_TEST
    printf("AUTOPLAY frames=%lu level=%u mode=%u lives=%u score=%u contacts=%u hash=%u\n",
        frames,m.level,m.mode,m.lives,m.score,hits,br_hash(&m));
#endif
    assert(m.mode==BR_WON && m.level==5 && !m.remaining && m.lives==3);
    assert(frames==32354 && m.score==2460 && br_hash(&m)==32403);
}

#ifdef STRESS_Z80_TEST
void system_main(void){run();stress_test_finished=1;stress_test_stop();}
#else
int main(void){run();return 0;}
#endif
