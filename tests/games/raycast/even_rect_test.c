#include "app_bitmap.h"
#include <assert.h>
#include <stdio.h>
static unsigned int fills,checks;
static unsigned long address;
#ifdef EVEN_RECT_Z80_TEST
volatile unsigned int even_rect_test_failure;
volatile unsigned char even_rect_test_finished;
void even_rect_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){even_rect_test_failure=__LINE__;even_rect_test_stop();}}while(0)
#endif
void app_vera_set_vram_addr(unsigned long addr,unsigned char inc) {assert(inc==0x10);address=addr;}
void app_platform_vera_fill_span(unsigned char value,unsigned char n) {
    assert(value==0x77 && n==2 && address==0x10502UL+(unsigned long)fills*160);++fills;
}
static unsigned char cancel(void) {return (unsigned char)(++checks>2);}
static void run(void) {
    assert(!app_bitmap_rect(5,8,4,4,7,0));assert(!app_bitmap_rect(4,8,3,4,7,0));
    assert(!app_bitmap_rect(4,8,0,4,7,0));assert(!app_bitmap_rect(318,8,4,4,7,0));
    assert(!app_bitmap_rect(4,239,4,4,7,0));assert(!app_bitmap_rect(4,8,4,4,16,0));assert(!fills);
    assert(app_bitmap_rect(4,8,4,4,7,0) && fills==4);fills=0;
    assert(!app_bitmap_rect(4,8,4,4,7,cancel) && fills==2 && checks==3);
}
#ifdef EVEN_RECT_Z80_TEST
void system_main(void) {run();even_rect_test_finished=1;even_rect_test_stop();}
#else
int main(void) {run();puts("PASS: even-edge rectangle bounds, rows and cancellation");return 0;}
#endif
