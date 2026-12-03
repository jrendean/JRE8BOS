#include "app_frame.h"
#include "app_vera_gfx.h"
#include "app_platform_vera.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char status,reads,acks,calls,mode,attributes[64];
static unsigned int address;
#ifdef MEDIA_Z80_TEST
volatile unsigned int media_test_failure;
volatile unsigned char media_test_finished;
void media_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { media_test_failure=__LINE__;media_test_stop(); } } while(0)
#endif
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    assert(reg==7);++reads;return status;
}
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    if(reg==7) {assert(value==1);status&=(unsigned char)~value;++acks;}
    else {assert(reg==3 && address<sizeof attributes);attributes[address++]=value;}
}
void app_vera_set_vram_addr(unsigned long at,unsigned char increment) {
    assert(at>=APP_VERA_SPRITE_ATTR_ADDR && at<APP_VERA_SPRITE_ATTR_ADDR+64 && increment==0x10);
    address=(unsigned int)(at-APP_VERA_SPRITE_ATTR_ADDR);
}
static unsigned char checkpoint(void) {
    ++calls;if(mode==1 && calls==2) status|=1;return mode==2;
}
static void run(void) {
    unsigned char i;
    status=0xA1;assert(app_frame_next(3,checkpoint)==APP_FRAME_OK);
    assert(status==0xA0 && reads==1 && acks==1 && !calls);
    mode=1;assert(app_frame_next(3,checkpoint)==APP_FRAME_OK);
    assert(status==0xA0 && calls==2 && acks==2);
    mode=calls=0;assert(app_frame_next(3,checkpoint)==APP_FRAME_TIMEOUT);
    assert(calls==3 && acks==2 && status==0xA0);
    calls=0;assert(app_frame_next(0,checkpoint)==APP_FRAME_TIMEOUT && !calls);
    mode=2;assert(app_frame_next(3,checkpoint)==APP_FRAME_ABORTED && calls==1 && acks==2);
    memset(attributes,0xAB,sizeof attributes);app_vera_sprite_move(4,511,239);
    for(i=0;i<sizeof attributes;++i)
        assert(attributes[i]==(i==34?255:i==35?1:i==36?239:i==37?0:0xAB));
}
#ifdef MEDIA_Z80_TEST
void system_main(void) {run();media_test_finished=1;media_test_stop();}
#else
int main(void) {run();puts("PASS: pending frame/timeout/abort and position-only sprite attributes");return 0;}
#endif
