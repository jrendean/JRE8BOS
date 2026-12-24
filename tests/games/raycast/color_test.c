#include "../../../src/apps/games/raycast/wall.h"
#include <assert.h>
#include <stdio.h>
#ifdef COLOR_Z80_TEST
volatile unsigned int color_test_failure;
volatile unsigned char color_test_finished;
void color_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){color_test_failure=__LINE__;color_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned int m;
    for(m=0;m<256;++m) {
        unsigned char expected=m==2?10:m==3?14:m==4?11:m==5?15:6;
        unsigned char actual=(unsigned char)RC_WALL_MATERIAL_COLOR(m);
#ifndef COLOR_Z80_TEST
        if(actual!=expected) printf("material=%u actual=%u expected=%u\n",m,actual,expected);
#endif
        assert(actual==expected);
    }
}
#ifdef COLOR_Z80_TEST
void system_main(void) {run();color_test_finished=1;color_test_stop();}
#else
int main(void) {run();puts("PASS: material color table and original fallback for every byte");return 0;}
#endif
