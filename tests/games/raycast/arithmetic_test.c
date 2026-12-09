#include "games/raycast/arithmetic.h"
#include <assert.h>
#include <stdio.h>
static unsigned int seed;
#ifdef ARITH_Z80_TEST
volatile unsigned int arith_test_failure;
volatile unsigned char arith_test_finished;
void arith_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){arith_test_failure=__LINE__;arith_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned int i,d;
    assert(rc_reciprocal(0)==65535u);
    for(i=1;i<=1024;++i) assert(rc_reciprocal(i)==65535u/i);
    seed=54321;
    for(i=0;i<2048;++i) {
        seed=seed*25173u+13849u;d=seed?seed:1;
        assert(rc_reciprocal(d)==65535u/d);
    }
    assert(rc_reciprocal(65535u)==1 && rc_reciprocal(32768u)==1 && rc_reciprocal(32767u)==2);
}
#ifdef ARITH_Z80_TEST
void system_main(void) {run();arith_test_finished=1;arith_test_stop();}
#else
int main(void) {run();puts("PASS: native/C exact reciprocal, small and full-range denominators");return 0;}
#endif
