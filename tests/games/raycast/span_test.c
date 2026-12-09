#include "app_platform_vera.h"
#include <assert.h>
#include <stdio.h>
static unsigned char bytes[255],received[255];
static unsigned int count;
#ifdef SPAN_Z80_TEST
volatile unsigned int span_test_failure;
volatile unsigned char span_test_finished;
void span_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){span_test_failure=__LINE__;span_test_stop();}}while(0)
#endif
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {assert(reg==3 && count<255);received[count++]=value;}
static void run(void) {
    unsigned int i;
    app_platform_vera_write_span(0,0);assert(!count);
    for(i=0;i<255;++i) bytes[i]=(unsigned char)(i^0xA5);
    app_platform_vera_write_span(bytes,255);assert(count==255);
    for(i=0;i<255;++i) assert(received[i]==bytes[i]);
    count=0;app_platform_vera_write_span(bytes+13,1);assert(count==1 && received[0]==bytes[13]);
}
#ifdef SPAN_Z80_TEST
void system_main(void) {run();span_test_finished=1;span_test_stop();}
#else
int main(void) {run();puts("PASS: bounded VERA buffer transport");return 0;}
#endif
