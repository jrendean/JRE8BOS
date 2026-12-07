#include "app_bitmap_text.h"
#include <string.h>
#include <stdio.h>
static unsigned char font[2048],bitmap[38400u];
static unsigned long address;
static unsigned int writes,checks;
static unsigned char cancel_after,read_advance,increment;
volatile unsigned int text_test_failure;
volatile unsigned char text_test_finished;
#define CHECK(c) do { if(!(c)) { text_test_failure=__LINE__; return; } } while(0)
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    if(reg==0) address=(address&0x1FF00UL)|value;
    else if(reg==1) address=(address&0x100FFUL)|((unsigned int)value<<8);
    else if(reg==2) { address=(address&0xFFFFUL)|((unsigned long)(value&1)<<16);increment=(unsigned char)((value>>4)==1); }
    else if(reg==3) {
        if(address<0x10000UL || address>=0x19600UL) { text_test_failure=__LINE__; return; }
        bitmap[(unsigned int)(address-0x10000UL)]=value; ++address; ++writes;
    }
}
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    unsigned char value;
    if(reg!=3 || address<0xF000UL || address>=0xF800UL) { text_test_failure=__LINE__; return 0; }
    value=font[(unsigned int)(address-0xF000UL)];
    if(read_advance && increment) ++address;
    return value;
}
static unsigned char cancel(void) { return (unsigned char)(++checks==cancel_after); }
static void run(void) {
    app_bitmap_text_cursor cursor;
    unsigned int row,at,previous,glyph;
    unsigned char mode,pixel,expected,source,ch;
    static const unsigned char text[3]={'A',0,'A'};
    memset(bitmap,0x22,sizeof bitmap); memset(font+'A'*8,0x81,8); font[0]=0xFF;
    cursor.x=1; cursor.y=1; cursor.foreground=15; cursor.background=1;
    CHECK(app_bitmap_text(&cursor,text,3,0)); CHECK(cursor.x==4 && cursor.y==1);
    for(row=0;row<8;++row) {
        at=1280+row*160+4;
        CHECK(bitmap[at]==0xF1 && bitmap[at+1]==0x11 && bitmap[at+2]==0x11 && bitmap[at+3]==0x1F);
    }
    CHECK(bitmap[1280+8]==0xFF && bitmap[0]==0x22);
    cursor.x=39; cursor.y=29; previous=writes;
    CHECK(app_bitmap_text(&cursor,text,3,0)); CHECK(cursor.x==0 && cursor.y==30 && writes-previous==32);
    CHECK(bitmap[38399u]==0x1F);
    cursor.x=1; cursor.y=0;
    CHECK(app_bitmap_text(&cursor,(const unsigned char*)"\nA\rA",4,0)); CHECK(cursor.x==1 && cursor.y==1);
    cursor.x=40; previous=writes; CHECK(!app_bitmap_text(&cursor,text,1,0) && writes==previous);
    cursor.x=0; cursor.foreground=16; CHECK(!app_bitmap_text(&cursor,text,1,0));
    cursor.foreground=15; checks=0; cancel_after=1;
    CHECK(!app_bitmap_text(&cursor,text,1,cancel) && writes==previous);
    CHECK(!app_bitmap_text(&cursor,0,1,0));
    CHECK(font['A'*8]==0x81 && !text_test_failure);
    /* Independent pixel oracle covers every glyph/page, all two-bit patterns,
     * every foreground/background index and both VERA read-counter behaviors. */
    for(glyph=0;glyph<sizeof font;++glyph) font[glyph]=(unsigned char)(glyph*73+(glyph>>3));
    for(mode=0;mode<2;++mode) {
        read_advance=mode;
        for(glyph=0;glyph<256;++glyph) {
            ch=(unsigned char)glyph;if(ch=='\r' || ch=='\n') continue;
            cursor.x=0;cursor.y=0;cursor.foreground=(unsigned char)(glyph&15);cursor.background=(unsigned char)(glyph>>4);
            CHECK(app_bitmap_text(&cursor,&ch,1,0));
            for(row=0;row<8;++row) {
                source=font[glyph*8+row];
                for(pixel=0;pixel<8;++pixel) {
                    expected=(source&(0x80>>pixel))?cursor.foreground:cursor.background;
                    CHECK(((bitmap[row*160+pixel/2]>>(pixel&1?0:4))&15)==expected);
                }
            }
        }
    }
    CHECK(!text_test_failure);text_test_finished=1;
}
void text_test_stop(void) {}
#ifdef _Z80
void system_main(void) { run(); text_test_stop(); }
#else
int main(void) { run(); if(text_test_failure) { printf("text failure at %u\n",text_test_failure); return 1; }
    puts("PASS: bitmap text glyphs/colors, wrapping/clipping, bytes, cancellation and stalled reads"); return 0; }
#endif
