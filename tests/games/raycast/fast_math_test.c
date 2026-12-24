#include "../../../src/apps/games/raycast/rays.h"
#include <assert.h>
#include <stdio.h>
rc_ray_entry* rc_ray_cached;
const uint8_t* rc_cast_map_source(void) {return 0;}
uint16_t rc_reciprocal(uint16_t value) {return value;}
#ifdef _Z80
#define TEST_CALL __z88dk_fastcall
#else
#define TEST_CALL
#endif
typedef struct {uint8_t fraction;uint16_t delta;} fraction_input;
uint16_t rc_fraction_test(const fraction_input*) TEST_CALL;
#ifdef FAST_Z80_TEST
volatile unsigned int fast_test_failure;
volatile unsigned char fast_test_finished;
void fast_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){fast_test_failure=__LINE__;fast_test_stop();}}while(0)
#endif
static void run(void) {
    static const uint16_t deltas[]={0,1,2,255,256,257,32767,32768u,65534u,65535u};
    fraction_input input;
    uint16_t d=0,f;
    uint8_t i;
    do {
        input.delta=d;input.fraction=0;assert(rc_fraction_test(&input)==0);
        input.fraction=128;assert(rc_fraction_test(&input)==d/2);
        ++d;
    } while(d);
    for(f=0;f<256;++f) for(i=0;i<sizeof deltas/sizeof deltas[0];++i) {
        input.delta=deltas[i];input.fraction=(uint8_t)f;
        assert(rc_fraction_test(&input)==(uint16_t)(((uint32_t)f*input.delta)>>8));
    }
}
#ifdef FAST_Z80_TEST
void system_main(void) {run();fast_test_finished=1;fast_test_stop();}
#else
int main(void) {run();puts("PASS: full-delta zero/half fractions and full-fraction boundaries");return 0;}
#endif
