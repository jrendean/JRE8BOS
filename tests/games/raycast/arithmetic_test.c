#include "../../../src/apps/games/raycast/arithmetic.h"
#include <assert.h>
#include <stdio.h>
#ifdef ARITH_Z80_TEST
volatile unsigned int arith_test_failure;
volatile unsigned char arith_test_finished;
void arith_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){arith_test_failure=__LINE__;arith_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned int d=1;
    assert(rc_reciprocal(0)==65535u);
    /* The guest unsigned int is 16 bits: wrap after the last nonzero divisor.
     * Exercise the entire domain, including both library width branches. */
    do {
        assert(rc_reciprocal(d)==65535u/d);
        ++d;
    } while(d);
    assert(rc_reciprocal(65535u)==1 && rc_reciprocal(32768u)==1 && rc_reciprocal(32767u)==2);
}
#ifdef ARITH_Z80_TEST
void system_main(void) {run();arith_test_finished=1;arith_test_stop();}
#else
int main(void) {run();puts("PASS: all 65536 reciprocal denominators, native/C exact results");return 0;}
#endif
