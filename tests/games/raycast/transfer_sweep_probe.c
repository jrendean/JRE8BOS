#include "app_platform_vera.h"
#include "app_vera_gfx.h"
unsigned char native_bytes[512];
volatile unsigned char native_finished;
void transient_main(void) {
    unsigned int i,count;
    unsigned char* source=native_bytes+((0xF0U-(unsigned int)native_bytes)&255);
    /* Force a page crossing for spans >=17 bytes, independent of placement. */
    for(i=0;i<256;++i) source[i]=(unsigned char)(i^0x5A);
    for(count=0;count<256;++count) {
        /* Ordinary lower VRAM avoids the palette/PSG register masks. */
        app_vera_set_vram_addr((unsigned long)count<<8,0x10);
        app_platform_vera_write_span(count?source:0,(unsigned char)count);
    }
    native_finished=1;for(;;) {}
}
