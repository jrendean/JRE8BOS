#include "../../src/apps/utils/app_pcm.h"
#include "app_platform_vera.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char regs[32],bytes[8],used,writes,resets;
#ifdef PCM_Z80_TEST
volatile unsigned int pcm_test_failure;
volatile unsigned char pcm_test_finished;
void pcm_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){pcm_test_failure=__LINE__;pcm_test_stop();}} while(0)
#endif
unsigned char app_platform_vera_read_reg(unsigned char reg) {assert(reg<32);return regs[reg];}
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    ++writes;
    if(reg==0x1B && (value&128)) ++resets;
    if(reg==0x1D) {assert(used<sizeof bytes);bytes[used++]=value;}
    else {assert(reg==0x1B || reg==0x1C);regs[reg]=reg==0x1B?value&63:value;}
}
static void run(void) {
    static const unsigned char data[4]={0,127,128,255};unsigned char count;
    regs[6]=0xA5;regs[7]=0xAB;regs[0x1B]=0x3F;
    regs[0x1C]=8;assert(!app_pcm_begin(12) && !writes);regs[0x1C]=0;
    assert(!app_pcm_begin(16) && !writes);
    assert(!app_pcm_volume(12) && !writes);
    assert(app_pcm_begin(12) && regs[0x1B]==(12|((APP_PCM_CHANNELS-1)<<4)) && !regs[0x1C]);
    assert(!app_pcm_begin(12));app_pcm_rate(8);assert(regs[0x1C]==8);
    assert(app_pcm_low());regs[0x1B]|=64;assert(app_pcm_empty());
#if APP_PCM_CHANNELS == 2
    app_platform_vera_pcm_write_planar(data,2);
    assert(used==4 && bytes[0]==0 && bytes[1]==128 && bytes[2]==127 && bytes[3]==255);
    count=writes;app_platform_vera_pcm_write_planar(data,0);assert(writes==count);
#else
    app_platform_vera_pcm_write(data,4);assert(used==4 && !memcmp(bytes,data,4));
    count=writes;app_platform_vera_pcm_write(data,0);assert(writes==count);
#endif
    count=resets;
    assert(app_pcm_volume(0) && !(regs[0x1B]&15));
    assert(app_pcm_volume(15) && (regs[0x1B]&15)==15);
    assert(!app_pcm_volume(16) && resets==count && used==4 && regs[0x1C]==8);
    app_pcm_rate(0);assert(!regs[0x1C] && resets==count && used==4);
    app_pcm_rate(8);assert(regs[0x1C]==8 && resets==count);
    app_pcm_stop();assert(!regs[0x1C] && regs[0x1B]==0x3F);
    assert(regs[6]==0xA5 && regs[7]==0xAB);count=writes;app_pcm_stop();assert(writes==count);
}
#ifdef PCM_Z80_TEST
void system_main(void){run();pcm_test_finished=1;pcm_test_stop();}
#else
int main(void){run();puts("PASS: PCM ownership, busy rejection, FIFO bytes, flags and cleanup");return 0;}
#endif
