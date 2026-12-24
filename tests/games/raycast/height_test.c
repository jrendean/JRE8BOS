#include "../../../src/apps/games/raycast/arithmetic.h"
#include <assert.h>
#include <stdio.h>
#ifdef HEIGHT_Z80_TEST
volatile unsigned int height_test_failure;
volatile unsigned char height_test_finished;
void height_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){height_test_failure=__LINE__;height_test_stop();}}while(0)
#endif
static uint8_t reference(unsigned int d) {
    unsigned int h=d?65535u/d:65535u;
    if(h>144) h=144;if(h<2) h=2;
    return (uint8_t)h;
}
static void check(unsigned int d) {
    uint8_t expected=reference(d);
    assert(rc_wall_height(d)==expected);
    assert(rc_wall_height(d)==expected); /* repeat-key path */
    assert(rc_wall_height(0)==144);
    assert(rc_wall_height(65535u)==2);
    assert(rc_wall_height(d)==expected); /* bounds must not corrupt the cache */
}
static void run(void) {
    unsigned int d=0;
    do {check(d);++d;} while(d);
    d=65535u;do {check(d);--d;} while(d);
}
#ifdef HEIGHT_Z80_TEST
void system_main(void) {run();height_test_finished=1;height_test_stop();}
#else
int main(void) {run();puts("PASS: exact clamped height, all denominators forward/reverse, repeats and bound interleaves");return 0;}
#endif
