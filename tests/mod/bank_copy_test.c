/* Private resident copy kernel: zero, tails, unaligned buffers and guards. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef _Z80
void memory_bank_copy_z80(void*,const void*,unsigned int) __z88dk_callee;
#define copy memory_bank_copy_z80
#else
#define copy memcpy
#endif
static unsigned char source[8195],destination[8195];
static const unsigned int lengths[]={63,64,65,127,128,129,255,256,257,511,512,513,1023,4095,8192};
#ifdef BANK_COPY_Z80_TEST
volatile unsigned int bank_copy_test_failure;
volatile unsigned char bank_copy_test_finished;
void bank_copy_test_stop(void){for(;;){}}
#undef assert
#define assert(e) do {if(!(e)){bank_copy_test_failure=__LINE__;bank_copy_test_stop();}} while(0)
#endif
static void check(unsigned int n) {
    memset(destination,0xA5,sizeof destination);
    copy(destination+2,source+1,n);
    assert(!memcmp(destination+2,source+1,n));
    assert(destination[0]==0xA5 && destination[1]==0xA5 && destination[n+2]==0xA5);
}
static void run(void) {
    unsigned int i;
    for(i=0;i<sizeof source;++i) source[i]=(unsigned char)(i*37+11);
    for(i=0;i<36;++i) check(i);
    for(i=0;i<sizeof lengths/sizeof lengths[0];++i) check(lengths[i]);
}
#ifdef BANK_COPY_Z80_TEST
void system_main(void){run();bank_copy_test_finished=1;bank_copy_test_stop();}
#else
int main(void){run();puts("PASS: resident copy tails, unaligned buffers and guards");return 0;}
#endif
