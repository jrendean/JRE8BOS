#include "app_bitmap.h"
#include "app_vera_gfx.h"
#include "app_platform_vera.h"

#ifndef APP_BITMAP_NO_PIXEL
void app_bitmap_pixel(int x,int y,unsigned char color) {
    unsigned long address; unsigned char byte;
    if(x<0 || x>=320 || y<0 || y>=240 || color>15) return;
    address=0x10000UL+(unsigned int)y*160u+(unsigned int)x/2;
    byte=app_vera_read_vram_byte(address);
    byte=(unsigned char)((x&1)?(byte&240)|color:(byte&15)|(color<<4));
    app_vera_set_vram_addr(address,0); app_platform_vera_write_reg(3,byte);
}
#endif
#ifndef APP_BITMAP_CIRCLE_ONLY
unsigned char app_bitmap_clear(unsigned char color,unsigned char (*checkpoint)(void)) {
    unsigned int left=38400u; unsigned char byte=(unsigned char)((color&15)*17);
    if(color>15) return 0;
    app_vera_set_vram_addr(0x10000UL,0x10);
    while(left) {
        if(checkpoint && checkpoint()) return 0;
        app_platform_vera_fill_block(byte);
        left-=256;
    }
    return 1;
}
#ifndef APP_BITMAP_NO_LINE
unsigned char app_bitmap_line(int x,int y,int x2,int y2,unsigned char color,unsigned char (*checkpoint)(void)) {
    /* Integer error accumulation selects each axis step without floating
     * point. Checked on-screen endpoints bound differences and doubled error
     * safely within signed 16 bits on every supported guest compiler. */
    int dx,dy,sx=1,sy=1,error,two;
    if(x<0 || x>=320 || y<0 || y>=240 || x2<0 || x2>=320 || y2<0 || y2>=240 || color>15) return 0;
    dx=x2-x; dy=y2-y;
    if(dx<0) { dx=-dx; sx=-1; } if(dy<0) { dy=-dy; sy=-1; }
    error=dx-dy;
    for(;;) {
        if(checkpoint && checkpoint()) return 0;
        app_bitmap_pixel(x,y,color); if(x==x2 && y==y2) return 1;
        two=error*2;
        if(two>-dy) { error-=dy; x+=sx; }
        if(two<dx) { error+=dx; y+=sy; }
    }
}
#endif /* APP_BITMAP_NO_LINE */
#endif
#ifndef APP_BITMAP_NO_CIRCLE
unsigned char app_bitmap_circle(int x,int y,int radius,unsigned char color,unsigned char (*checkpoint)(void)) {
    /* Walk one octant using a midpoint error, reflect into eight positions,
     * and let pixel's bounds check clip off-screen reflections. */
    int a,b=0,error;
    if(x<0 || x>=320 || y<0 || y>=240 || radius<0 || radius>319 || color>15) return 0;
    a=radius; error=1-radius;
    while(a>=b) {
        if(checkpoint && checkpoint()) return 0;
        app_bitmap_pixel(x+a,y+b,color); app_bitmap_pixel(x+b,y+a,color);
        app_bitmap_pixel(x-a,y+b,color); app_bitmap_pixel(x-b,y+a,color);
        app_bitmap_pixel(x+a,y-b,color); app_bitmap_pixel(x+b,y-a,color);
        app_bitmap_pixel(x-a,y-b,color); app_bitmap_pixel(x-b,y-a,color);
        ++b;
        if(error<0) error+=2*b+1;
        else { --a; error+=2*(b-a)+1; }
    }
    return 1;
}
#endif
