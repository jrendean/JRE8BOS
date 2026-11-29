#include "app_bitmap_text.h"
#include "app_platform_vera.h"
static void address(unsigned int offset,unsigned char high) {
    app_platform_vera_write_reg(5,0);
    app_platform_vera_write_reg(0,(unsigned char)offset);
    app_platform_vera_write_reg(1,(unsigned char)(offset>>8));
    app_platform_vera_write_reg(2,(unsigned char)(0x10|high));
}
unsigned char app_bitmap_text(app_bitmap_text_cursor* cursor,const unsigned char* text,
                             unsigned int length,unsigned char (*checkpoint)(void)) {
    unsigned char row,pair,bits,value,c;
    unsigned int font,offset;
    if(!cursor || (length && !text) || cursor->x>=40 || cursor->y>=30 || cursor->foreground>15 || cursor->background>15) return 0;
    while(length-- && cursor->y<30) {
        if(checkpoint && checkpoint()) return 0;
        c=*text++;
        if(c=='\r') cursor->x=0;
        else if(c=='\n') { cursor->x=0; ++cursor->y; }
        else {
            font=0xF000U+(unsigned int)c*8;
            offset=(unsigned int)cursor->y*1280+(unsigned int)cursor->x*4;
            for(row=0;row<8;++row) {
                /* Explicit font addressing also works with stalled DATA0 reads. */
                address(font+row,0); bits=app_platform_vera_read_reg(3);
                address(offset,1);
                for(pair=0;pair<4;++pair) {
                    value=(unsigned char)((bits&0x80?cursor->foreground:cursor->background)<<4);
                    value|=bits&0x40?cursor->foreground:cursor->background;
                    app_platform_vera_write_reg(3,value); bits<<=2;
                }
                offset+=160;
            }
            if(++cursor->x==40) { cursor->x=0; ++cursor->y; }
        }
    }
    return 1;
}
