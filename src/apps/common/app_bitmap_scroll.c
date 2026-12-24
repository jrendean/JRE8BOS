#include "app_bitmap.h"
#include "app_platform_vera.h"

static void address(unsigned char port,unsigned int offset) {
    app_platform_vera_write_reg(5,port);
    app_platform_vera_write_reg(0,(unsigned char)offset);
    app_platform_vera_write_reg(1,(unsigned char)(offset>>8));
    app_platform_vera_write_reg(2,0x11);
}
unsigned char app_bitmap_scroll_up(unsigned char pixels,unsigned char color,unsigned char (*checkpoint)(void)) {
    unsigned int source,remaining,total,blank;
    unsigned char tail;
    if(!pixels || pixels>240 || color>15) return 0;
    if(checkpoint && checkpoint()) return 0;
    source=(unsigned int)pixels*160; blank=source;
    total=remaining=38400U-source;
    address(1,0); address(0,source);
    while(remaining) {
        /* Explicit low addresses work with either incrementing or stalled
         * DATA0 reads. DATA1 writes advance the independent destination. */
        app_platform_vera_write_reg(0,(unsigned char)source);
        app_platform_vera_write_reg(4,app_platform_vera_read_reg(3));
        if(!(++source&255)) app_platform_vera_write_reg(1,(unsigned char)(source>>8));
        if(!(--remaining&255)) {
            if(checkpoint && checkpoint()) return 0;
            address(1,total-remaining); address(0,source);
        }
    }
    address(0,total);
    color|=(unsigned char)(color<<4);
    while(blank>=256) {
        app_platform_vera_fill_block(color); blank-=256;
        if(checkpoint && checkpoint()) return 0;
        address(0,38400U-blank);
    }
    tail=(unsigned char)blank;
    while(tail--) app_platform_vera_write_reg(3,color);
    return 1;
}
