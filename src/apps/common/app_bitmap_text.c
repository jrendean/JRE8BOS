#include "app_bitmap_text.h"
#include "app_platform_vera.h"
#ifndef APP_BITMAP_TEXT_PREFETCH
static void address(unsigned int offset,unsigned char high) {
    app_platform_vera_write_reg(5,0);
    app_platform_vera_write_reg(0,(unsigned char)offset);
    app_platform_vera_write_reg(1,(unsigned char)(offset>>8));
    app_platform_vera_write_reg(2,(unsigned char)(0x10|high));
}
#endif
unsigned char app_bitmap_text(app_bitmap_text_cursor* cursor,const unsigned char* text,
                             unsigned int length,unsigned char (*checkpoint)(void)) {
    unsigned char row,pair,bits,value,c;
    unsigned int font,offset;
#ifdef APP_BITMAP_TEXT_PREFETCH
    unsigned char rows[8],colors[4];
#endif
    if(!cursor || (length && !text) || cursor->x>=40 || cursor->y>=30 || cursor->foreground>15 || cursor->background>15) return 0;
    while(length-- && cursor->y<30) {
        if(checkpoint && checkpoint()) return 0;
        c=*text++;
        if(c=='\r') cursor->x=0;
        else if(c=='\n') { cursor->x=0; ++cursor->y; }
        else {
            font=0xF000U+(unsigned int)c*8;
            offset=(unsigned int)cursor->y*1280+(unsigned int)cursor->x*4;
#ifdef APP_BITMAP_TEXT_PREFETCH
            /* A glyph is eight-byte aligned: its rows share one address page.
             * Fetch before writing bitmap data so CTRL/address-high need only
             * change once per glyph. Explicit lows tolerate stalled DATA0 reads.
             * Keep this optional for consumers with tighter code/stack budgets. */
            colors[0]=(unsigned char)(cursor->background*17);
            colors[1]=(unsigned char)((cursor->background<<4)|cursor->foreground);
            colors[2]=(unsigned char)((cursor->foreground<<4)|cursor->background);
            colors[3]=(unsigned char)(cursor->foreground*17);
            app_platform_vera_write_reg(5,0);
            app_platform_vera_write_reg(1,(unsigned char)(font>>8));
            app_platform_vera_write_reg(2,0);
            for(row=0;row<8;++row) {
                app_platform_vera_write_reg(0,(unsigned char)(font+row));
                rows[row]=app_platform_vera_read_reg(3);
            }
            app_platform_vera_write_reg(2,0x11);
#endif
            for(row=0;row<8;++row) {
#ifdef APP_BITMAP_TEXT_PREFETCH
                app_platform_vera_write_reg(0,(unsigned char)offset);
                app_platform_vera_write_reg(1,(unsigned char)(offset>>8));
                bits=rows[row];
#else
                /* Explicit font addressing also works with stalled DATA0 reads. */
                address(font+row,0); bits=app_platform_vera_read_reg(3);
                address(offset,1);
#endif
                for(pair=0;pair<4;++pair) {
#ifdef APP_BITMAP_TEXT_PREFETCH
                    value=colors[bits>>6];
#else
                    value=(unsigned char)((bits&0x80?cursor->foreground:cursor->background)<<4);
                    value|=bits&0x40?cursor->foreground:cursor->background;
#endif
                    app_platform_vera_write_reg(3,value); bits<<=2;
                }
                offset+=160;
            }
            if(++cursor->x==40) { cursor->x=0; ++cursor->y; }
        }
    }
    return 1;
}
