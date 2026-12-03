#include "app_bitmap.h"
#include "app_vera_gfx.h"
#include "app_platform_vera.h"
unsigned char app_bitmap_rect(unsigned int x,unsigned int y,unsigned int width,
    unsigned int height,unsigned char color,unsigned char (*checkpoint)(void)) {
    unsigned int row,left,right,n; unsigned char byte;
    if(!width || !height || x>=320 || y>=240 || width>320-x || height>240-y || color>15) return 0;
    byte=(unsigned char)(color|(color<<4));
    for(row=y;row<y+height;++row) {
        if(checkpoint && checkpoint()) return 0;
        left=x; right=x+width;
        if(left&1) app_bitmap_pixel(left++,row,color);
        if(right&1) app_bitmap_pixel(--right,row,color);
        if(left<right) {
            app_vera_set_vram_addr(0x10000UL+row*160U+left/2,0x10);
            n=(right-left)/2;app_platform_vera_fill_span(byte,(unsigned char)n);
        }
    }
    return 1;
}
