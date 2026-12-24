#include "../../../src/apps/games/raycast/dda.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
/* The portable leaf is retained as an executable oracle for the private ABI.
 * Full ray output is checked separately against the frozen original caster. */
void rc_dda_reference(rc_dda*) RC_DDA_CALL;
static unsigned char map[256];
static rc_dda actual,expected;
static unsigned int seed;
static unsigned int random16(void) {seed=seed*25173u+13849u;return seed;}
#ifdef DDA_Z80_TEST
volatile unsigned int dda_test_failure;
volatile unsigned char dda_test_finished;
void dda_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){dda_test_failure=__LINE__;dda_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned int i,j;
    seed=12345;
    for(i=0;i<2048;++i) {
        /* Include empty maps (32-step limit), edge exits, ties, large unsigned
         * distances and wrapping sums, plus positive and negative directions. */
        for(j=0;j<256;++j) map[j]=(i&3)?(unsigned char)((random16()>>12)==0?1+(j&3):0):0;
        actual.sx=random16();actual.sy=(i&7)?random16():actual.sx;
        actual.tx=random16();actual.ty=random16();
        actual.mx=(unsigned char)(random16()>>12);actual.my=(unsigned char)(random16()>>12);
        actual.stepx=(i&1)?1:-1;actual.stepy=(i&2)?1:-1;
        actual.distance=256;actual.side=0;actual.material=1;actual.map=map;
        memcpy(&expected,&actual,sizeof actual);
        rc_dda_reference(&expected);rc_dda_walk(&actual);
        assert(!memcmp(&actual,&expected,sizeof actual));
    }
}
#ifdef DDA_Z80_TEST
void system_main(void) {
    run();dda_test_finished=1;dda_test_stop();
}
#else
int main(void) {run();puts("PASS: 2048 native/C DDA records including ties, exits, wrap and step limit");return 0;}
#endif
