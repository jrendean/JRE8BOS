#include "../../../src/apps/games/brickrun/motion.h"
#include <assert.h>
#include <stdio.h>
static br_mouse_axis axis;
static br_menu_repeat repeat;
#ifdef MOTION_Z80_TEST
volatile unsigned int motion_test_failure;
volatile unsigned char motion_test_finished;
void motion_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { motion_test_failure=__LINE__;motion_test_stop(); } } while(0)
#endif
static void run(void) {
    unsigned int position,old;unsigned char i;
    br_mouse_align(&axis,128);position=128;
    for(i=0;i<4;++i) position=br_mouse_step(&axis,position,1,1);
    assert(position==129);
    for(i=0;i<4;++i) position=br_mouse_step(&axis,position,-1,1);
    assert(position==128 && axis.target_q==512);
    for(i=0;i<100;++i) {
        position=br_mouse_step(&axis,position,1,1);assert(position>=127 && position<=129);
        position=br_mouse_step(&axis,position,-1,1);assert(position==128);
    }
    /* Preserve burst distance without ever applying the whole backlog at once. */
    for(i=0;i<8;++i) {old=position;position=br_mouse_step(&axis,position,32,1);assert(position>=old && position-old<=BR_MOUSE_STEP);}
    assert(position==192);
    for(i=0;i<8;++i) {old=position;position=br_mouse_step(&axis,position,-32,1);assert(position<=old && old-position<=BR_MOUSE_STEP);}
    assert(position==128);
    position=br_mouse_step(&axis,position,32767,4);assert(position==136 && axis.target_q==1024);
    for(i=0;i<32;++i) position=br_mouse_step(&axis,position,0,4);
    assert(position==256);
    position=br_mouse_step(&axis,position,(-32767-1),4);assert(position==248 && !axis.target_q);
    for(i=0;i<32;++i) position=br_mouse_step(&axis,position,0,4);
    assert(position==0);
    /* A fresh mouse gesture starts at the keyboard/SNES position, not its old target. */
    br_mouse_align(&axis,200);position=br_mouse_step(&axis,200,-20,1);assert(position==195);
    br_mouse_align(&axis,128);position=br_mouse_step(&axis,128,20,4);assert(position==136);
    position=br_mouse_step(&axis,position,0,4);assert(position==144);
    position=br_mouse_step(&axis,position,0,4);assert(position==148);
    br_mouse_align(&axis,128);assert(br_mouse_step(&axis,128,4,0)==129);
    br_mouse_align(&axis,128);assert(br_mouse_step(&axis,128,4,5)==129);
    br_menu_clear(&repeat);assert(br_menu_step(&repeat,8)==8);
    for(i=0;i<15;++i) assert(!br_menu_step(&repeat,8));
    assert(br_menu_step(&repeat,8)==8);
    for(i=0;i<4;++i) assert(!br_menu_step(&repeat,8));
    assert(br_menu_step(&repeat,8)==8);
    assert(!br_menu_step(&repeat,0));assert(br_menu_step(&repeat,8)==8);
    assert(br_menu_step(&repeat,4)==4); /* Opposite direction moves immediately. */
}
#ifdef MOTION_Z80_TEST
void system_main(void) {run();motion_test_finished=1;motion_test_stop();}
#else
int main(void) {run();puts("PASS: fractional mouse gain, bounded bursts, signs, limits and handoff");return 0;}
#endif
