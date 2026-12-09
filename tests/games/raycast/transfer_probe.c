#include "app_platform_vera.h"
#include "app_vera_gfx.h"
unsigned char native_bytes[256];
volatile unsigned char native_finished;
void transient_main(void) {
    unsigned int i;
    for(i=0;i<256;++i) native_bytes[i]=(unsigned char)(i^0xA5);
    app_vera_set_vram_addr(0x4000UL,0x10);
    app_platform_vera_write_span(0,0);
    app_vera_set_vram_addr(0x5000UL,0x10);
    app_platform_vera_write_span(native_bytes+255,1);
    app_vera_set_vram_addr(0x5100UL,0x10);
    app_platform_vera_write_span(native_bytes+1,255);
    app_vera_set_vram_addr(0x10000UL,0xD0);
    app_platform_vera_write_span(native_bytes,144);
    app_vera_set_vram_addr(0x6000UL,0x10);
    app_platform_vera_fill_span(0x3C,0);
    app_vera_set_vram_addr(0x6001UL,0x10);
    app_platform_vera_fill_span(0x3C,1);
    app_vera_set_vram_addr(0x6100UL,0x10);
    app_platform_vera_fill_span(0x69,255);
    app_vera_set_vram_addr(0x6300UL,0x10);
    app_platform_vera_fill_block(0x7B);
    native_finished=1;
    for(;;) {}
}
