#include "../../../src/apps/games/raycast/wall.h"
#include "../../../src/apps/games/raycast/columns.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void rc_wall_reference(rc_wall*) RC_WALL_CALL;
#ifdef RC_WALL_PLANS
uint8_t rc_wall_plan=1;
/* Exercise the aligned native path with both guard bytes in bounds. */
static uint8_t storage[144+257],*guarded;
#else
static uint8_t guarded[146];
#endif
static uint8_t reference[144];
static rc_wall w,r;
static const unsigned char colors[6]={2,4,5,6,10,15};
#ifndef WALL_TEST_FIRST_MODE
#define WALL_TEST_FIRST_MODE 0
#endif
#ifndef WALL_TEST_LAST_MODE
#define WALL_TEST_LAST_MODE 2
#endif
#ifdef WALL_Z80_TEST
volatile unsigned int wall_test_failure;
volatile unsigned char wall_test_finished;
void wall_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){wall_test_failure=__LINE__;wall_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned char h,c,t,index,mode,y;
#ifdef RC_WALL_PLANS
    guarded=storage+255-((uintptr_t)storage&255);
#endif
    w.pixels=guarded+1;r.pixels=reference;
    for(mode=WALL_TEST_FIRST_MODE;mode<WALL_TEST_LAST_MODE;++mode) for(h=2;h<=144;++h) for(index=0;index<6;++index) for(t=0;t<16;++t) {
        rc_column_half=mode;
        c=colors[index];
        memset(guarded,0xCD,146);w.height=r.height=h;w.color=r.color=c;w.texture=r.texture=t;
#ifdef WALL_TEST_STYLE_KEY
        w.texture=RC_WALL_TEXTURE_KEY(t);
#endif
        rc_wall_reference(&r);
#ifdef RC_WALL_PLANS
        if(h>=17) reference[(144-h)/2+h-1]=0x11;
#endif
        rc_wall_build(&w);
        assert(guarded[0]==0xCD && guarded[145]==0xCD);
        for(y=0;y<144;++y) assert(guarded[y+1]==(mode && (y&1)?0xCD:reference[y]));
#ifdef WALL_TEST_STYLE_KEY
        assert(w.texture==RC_WALL_TEXTURE_KEY(t));
#else
        assert(w.texture==t);
#endif
        assert(w.height==h && w.color==c && w.pixels==guarded+1);
    }
}
#ifdef WALL_Z80_TEST
void system_main(void) {run();wall_test_finished=1;wall_test_stop();}
#else
int main(void) {run();puts("PASS: every wall height/texture, six boundary colors, frozen raster and output guards");return 0;}
#endif
