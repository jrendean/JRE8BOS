#include "games/raycast/wall.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void rc_wall_reference(rc_wall*) RC_WALL_CALL;
static uint8_t guarded[146],reference[144];
static rc_wall w,r;
static const unsigned char colors[6]={2,4,5,6,10,15};
#ifdef WALL_Z80_TEST
volatile unsigned int wall_test_failure;
volatile unsigned char wall_test_finished;
void wall_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){wall_test_failure=__LINE__;wall_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned char h,c,t,index;
    w.pixels=guarded+1;r.pixels=reference;
    for(h=2;h<=144;++h) for(index=0;index<6;++index) for(t=0;t<16;++t) {
        c=colors[index];
        memset(guarded,0xCD,sizeof guarded);w.height=r.height=h;w.color=r.color=c;w.texture=r.texture=t;
        rc_wall_reference(&r);rc_wall_build(&w);
        assert(guarded[0]==0xCD && guarded[145]==0xCD && !memcmp(guarded+1,reference,144));
        assert(w.height==h && w.color==c && w.texture==t && w.pixels==guarded+1);
    }
}
#ifdef WALL_Z80_TEST
void system_main(void) {run();wall_test_finished=1;wall_test_stop();}
#else
int main(void) {run();puts("PASS: every wall height/texture, six boundary colors, frozen raster and output guards");return 0;}
#endif
