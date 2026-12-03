#include "app_bitmap.h"
#include "app_platform_vera.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char image[38402U];
static unsigned long address;
static unsigned int writes,checks,cancel_at;
#ifdef RECT_Z80_TEST
volatile unsigned int rect_test_failure;
volatile unsigned char rect_test_finished;
void rect_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { rect_test_failure=__LINE__; rect_test_stop(); } } while(0)
#endif
void app_vera_set_vram_addr(unsigned long at,unsigned char increment) { (void)increment;address=at; }
unsigned char app_vera_read_vram_byte(unsigned long at) {
    assert(at>=0x10000UL && at<0x19600UL);return image[(unsigned int)(at-0x10000UL)+1];
}
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    assert(reg==3 && address>=0x10000UL && address<0x19600UL);
    image[(unsigned int)(address-0x10000UL)+1]=value;++address;++writes;
}
void app_platform_vera_fill_block(unsigned char value) {
    unsigned int i;for(i=0;i<256;++i) app_platform_vera_write_reg(3,value);
}
static unsigned char cancel(void) { return (unsigned char)(++checks==cancel_at); }
static void reset(void) {
    memset(image,0xAB,sizeof image);image[0]=0xCD;image[38401U]=0xEF;
    writes=checks=cancel_at=0;
}
static void run(void) {
    unsigned int x,y,at;unsigned char i,expected,actual;
    static const unsigned int boxes[5][4]={{3,2,7,3},{0,0,320,240},{319,239,1,1},{0,239,1,1},{2,3,1,5}};
    for(i=0;i<5;++i) {
        reset();assert(app_bitmap_rect(boxes[i][0],boxes[i][1],boxes[i][2],boxes[i][3],9,cancel));
        for(y=0;y<240;++y) for(x=0;x<320;++x) {
            at=y*160+x/2;actual=(unsigned char)((x&1)?image[at+1]&15:image[at+1]>>4);
            expected=(x>=boxes[i][0] && x<boxes[i][0]+boxes[i][2] && y>=boxes[i][1] && y<boxes[i][1]+boxes[i][3])?9:(x&1)?11:10;
            assert(actual==expected);
        }
        assert(image[0]==0xCD && image[38401U]==0xEF);
    }
    reset();assert(!app_bitmap_rect(320,0,1,1,0,cancel));assert(!app_bitmap_rect(0,240,1,1,0,cancel));
    assert(!app_bitmap_rect(0,0,0,1,0,cancel));assert(!app_bitmap_rect(0,0,1,0,0,cancel));
    assert(!app_bitmap_rect(1,0,65535U,1,0,cancel));assert(!app_bitmap_rect(0,1,1,65535U,0,cancel));
    assert(!app_bitmap_rect(0,0,1,1,16,cancel));assert(!writes && !checks);
    cancel_at=1;assert(!app_bitmap_rect(0,0,320,240,0,cancel));assert(!writes);
    reset();cancel_at=3;assert(!app_bitmap_rect(0,0,320,240,0,cancel));assert(writes==320);
    assert(image[0]==0xCD && image[38401U]==0xEF && image[321]==0xAB);
    reset();app_vera_set_vram_addr(0x10000UL,0x10);
    app_platform_vera_fill_span(5,0);assert(!writes);
    app_platform_vera_fill_span(5,255);assert(writes==255);
    for(x=1;x<=255;++x) assert(image[x]==5);
    assert(image[256]==0xAB && image[0]==0xCD && image[38401U]==0xEF);
}
#ifdef RECT_Z80_TEST
void system_main(void) { run();rect_test_finished=1;rect_test_stop(); }
#else
int main(void) { run();puts("PASS: packed rectangle bounds, neighbors, full surface and cancellation");return 0; }
#endif
