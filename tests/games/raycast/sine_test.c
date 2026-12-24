#include "../../../src/apps/games/raycast/model.h"
#include <assert.h>
#include <stdio.h>
#ifdef SINE_Z80_TEST
volatile unsigned int sine_test_failure;
volatile unsigned char sine_test_finished;
void sine_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){sine_test_failure=__LINE__;sine_test_stop();}}while(0)
#endif
static void run(void) {
    static const int16_t original[17]={0,25,50,74,98,121,142,162,181,198,213,226,237,245,251,255,256};
    unsigned int angle;
    uint8_t index;
    int16_t value;
    for(angle=0;angle<256;++angle) {
        index=(uint8_t)(angle&63);if(index>32) index=64-index;
        value=original[index>>1];
        if(index&1) value=(value+original[(index>>1)+1])/2;
        if(angle&64) value=-value;
        assert(rc_sin((uint8_t)angle)==value);
    }
}
#ifdef SINE_Z80_TEST
void system_main(void) {run();sine_test_finished=1;sine_test_stop();}
#else
int main(void) {run();puts("PASS: all 256 sine inputs, exact former interpolation and signed peaks");return 0;}
#endif
