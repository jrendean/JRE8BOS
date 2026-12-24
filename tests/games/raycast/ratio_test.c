#include "../../../src/apps/games/raycast/model.h"
#include <assert.h>
#include <stdio.h>
int8_t rc_ratio_reference(int16_t,uint16_t);
#ifndef RATIO_PART
#define RATIO_PART 0
#endif
#ifdef RATIO_Z80_TEST
volatile unsigned int ratio_test_failure;
volatile unsigned char ratio_test_finished;
void ratio_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){ratio_test_failure=__LINE__;ratio_test_stop();}}while(0)
#endif
static void check(int16_t side,uint16_t depth) {
    int8_t expected=rc_ratio_reference(side,depth);
#ifdef _Z80
    assert(rc_ratio64(side,depth)==expected);
#endif
    if(depth<=32767) {
        uint16_t magnitude=(uint16_t)(side<0?-(int32_t)side:side);
        uint8_t quotient=magnitude>=depth?64:(uint8_t)(((uint32_t)magnitude*64)/depth);
        assert(expected==(side<0?-(int8_t)quotient:(int8_t)quotient));
    }
}
static void run(void) {
    static const int16_t sides[8]={-32768L,-32767,-4096,-1,0,1,4096,32767};
    uint16_t value=0;uint8_t i;
    do {
        if((value&1)==RATIO_PART) {
            check((int16_t)value,64);check((int16_t)value,4096);check((int16_t)value,32767);
            for(i=0;i<8;++i) check(sides[i],value);
        }
        ++value;
    } while(value);
}
#ifdef RATIO_Z80_TEST
void system_main(void) {run();ratio_test_finished=1;ratio_test_stop();}
#else
int main(void) {run();puts("PASS: frozen ratio and independent projection-domain arithmetic");return 0;}
#endif
