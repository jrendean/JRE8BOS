#include "../../../src/apps/games/raycast/render_order.h"
#include <assert.h>
#include <stdio.h>
static uint8_t seen[80];
#ifdef ORDER_Z80_TEST
volatile unsigned int order_test_failure;
volatile unsigned char order_test_finished;
void order_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){order_test_failure=__LINE__;order_test_stop();}}while(0)
#endif
static void run(void) {
    uint8_t i,col,even=38,right=40,expected;
    for(i=0;i<80;++i) {
        col=rc_render_column(i);
        expected=(i&2)?right:even;
        if(i&1) ++expected;
        assert(col==expected && col<80 && !seen[col]);seen[col]=1;
        if((i&3)==3) {even-=2;right+=2;}
    }
    for(i=0;i<80;++i) assert(seen[i]);
}
#ifdef ORDER_Z80_TEST
void system_main(void) {run();order_test_finished=1;order_test_stop();}
#else
int main(void) {run();puts("PASS: center-out order, full permutation and adjacent pairs");return 0;}
#endif
