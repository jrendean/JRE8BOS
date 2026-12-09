#include "games/raycast/render_order.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char seen[80];
#ifdef ORDER_Z80_TEST
volatile unsigned int order_test_failure;
volatile unsigned char order_test_finished;
void order_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){order_test_failure=__LINE__;order_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned char i,col,last=0,distance;
    memset(seen,0,sizeof seen);
    for(i=0;i<80;++i) {
        col=rc_render_column(i);assert(col<80 && !seen[col]);seen[col]=1;
        assert((col&1)==(i&1));
        if(i&1) assert(col==rc_render_column(i-1)+1);
        else {distance=col<39?39-col:col-39;assert(distance>=last);last=distance;}
    }
    assert(rc_render_column(0)==38 && rc_render_column(1)==39);
    assert(rc_render_column(2)==40 && rc_render_column(3)==41);
    for(i=0;i<80;++i) assert(seen[i]);
}
#ifdef ORDER_Z80_TEST
void system_main(void) {run();order_test_finished=1;order_test_stop();}
#else
int main(void) {run();puts("PASS: center-first complete permutation, intact pairs and nondecreasing center distance");return 0;}
#endif
