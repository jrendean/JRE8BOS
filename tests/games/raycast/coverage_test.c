#include "../../../src/apps/games/raycast/foreground.h"
#include "../../../src/apps/games/raycast/wall.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static rc_billboard actors[8],saved[8];
#ifdef COVERAGE_Z80_TEST
volatile unsigned int coverage_test_failure;
volatile unsigned char coverage_test_finished;
void coverage_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){coverage_test_failure=__LINE__;coverage_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned int n;
    unsigned char i,col,expected,mask;
    for(n=0;n<512;++n) {
        for(i=0;i<8;++i) {
            /* Sweep every byte at each edge, including reversed and clipped
             * spans. Disappearing actors must lose their old identity bits. */
            actors[i].left=(unsigned char)(n+i*37);
            actors[i].right=n&256?(unsigned char)(n-i*19):79;
            actors[i].height=(n+i)%5?4+i:0;
            actors[i].depth=n+i;actors[i].center=i-4;
        }
        memcpy(saved,actors,sizeof actors);
        rc_coverage_build(actors);
        for(col=0;col<80;++col) {
            expected=0;mask=1;
            /* Independent per-column predicate, rather than the production
             * per-actor span writer. */
            for(i=0;i<8;++i) {
                if(actors[i].height && col>=actors[i].left && col<=actors[i].right)
                    expected|=mask;
                mask<<=1;
            }
            assert(rc_actor_columns[col]==expected);
#ifdef RC_PAIR_TAG_TEST
#ifdef RC_WALL_PAIR_OVERPAINT
            assert(rc_wall_pair_tag(col)==((col&1 || (col>=40 && col<=44) || expected)?255:col+1));
#else
            assert(rc_wall_pair_tag(col)==((col&1 || (col>=35 && col<=44) || expected)?255:col+1));
#endif
#endif
        }
        assert(!memcmp(actors,saved,sizeof actors));
    }
    memset(actors,0,sizeof actors);rc_coverage_build(actors);
    for(col=0;col<80;++col) assert(!rc_actor_columns[col]);
}
#ifdef COVERAGE_Z80_TEST
void system_main(void) {run();coverage_test_finished=1;coverage_test_stop();}
#else
int main(void) {run();puts("PASS: actor coverage, clipped/reversed spans, disappearance and immutable sources");return 0;}
#endif
