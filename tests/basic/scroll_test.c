#include "app_bitmap.h"
#include <assert.h>
#include <stdio.h>
static unsigned char bitmap[38402U],selected,increment[2],stalled;
static unsigned long addr[2];
static unsigned int checks,cancel_at,writes;
#ifdef SCROLL_Z80_TEST
volatile unsigned int scroll_test_failure;
volatile unsigned char scroll_test_finished;
void scroll_test_stop(void) { scroll_test_finished=1; for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { scroll_test_failure=__LINE__; scroll_test_stop(); } } while(0)
#endif
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    unsigned char port;
    if(reg==5) { selected=value&1; return; }
    if(reg==0) addr[selected]=(addr[selected]&0x1FF00UL)|value;
    else if(reg==1) addr[selected]=(addr[selected]&0x100FFUL)|((unsigned long)value<<8);
    else if(reg==2) { addr[selected]=(addr[selected]&65535UL)|((unsigned long)(value&1)<<16); increment[selected]=(unsigned char)(value>>4); }
    else {
        assert(reg==3 || reg==4); port=(unsigned char)(reg-3);
        assert(addr[port]>=0x10000UL && addr[port]<0x19600UL);
        bitmap[(unsigned int)(addr[port]-0x10000UL)+1]=value; ++writes;
        if(increment[port]) ++addr[port];
    }
}
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    unsigned char value;
    assert(reg==3 && addr[0]>=0x10000UL && addr[0]<0x19600UL);
    value=bitmap[(unsigned int)(addr[0]-0x10000UL)+1];
    if(!stalled && increment[0]) ++addr[0];
    return value;
}
static unsigned char checkpoint(void) { return (unsigned char)(++checks==cancel_at); }
static unsigned char pattern(unsigned int n) { return (unsigned char)(n^(n>>8)); }
static void reset(void) {
    unsigned int i;
    for(i=0;i<38400U;++i) bitmap[i+1]=pattern(i);
    bitmap[0]=0xAB; bitmap[38401U]=0xCD; checks=cancel_at=writes=0;
}
static void run(void) {
    static const unsigned char pixels[]={1,8,16,239,240};
    unsigned char test; unsigned int i,shift;
    for(stalled=0;stalled<2;++stalled) for(test=0;test<sizeof pixels;++test) {
        reset(); shift=(unsigned int)pixels[test]*160;
        assert(app_bitmap_scroll_up(pixels[test],6,checkpoint));
        for(i=0;i<38400U;++i)
            assert(bitmap[i+1]==(i<38400U-shift?pattern(i+shift):0x66));
        assert(writes==38400U && bitmap[0]==0xAB && bitmap[38401U]==0xCD);
    }
    reset(); assert(!app_bitmap_scroll_up(0,0,checkpoint)); assert(!writes);
    assert(!app_bitmap_scroll_up(241,0,checkpoint)); assert(!writes);
    assert(!app_bitmap_scroll_up(1,16,checkpoint)); assert(!writes);
    cancel_at=1; assert(!app_bitmap_scroll_up(8,0,checkpoint)); assert(!writes);
    reset(); cancel_at=3; assert(!app_bitmap_scroll_up(8,0,checkpoint));
    assert(writes && writes<38400U && bitmap[0]==0xAB && bitmap[38401U]==0xCD);
}
#ifdef SCROLL_Z80_TEST
void system_main(void) { run(); scroll_test_finished=1; scroll_test_stop(); }
#else
int main(void) { run(); puts("PASS: bitmap scroll, both read modes, bounds, fill and cancellation"); return 0; }
#endif
