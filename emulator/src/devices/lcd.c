#include "jre8emu/lcd.h"
#include <string.h>

#include "lcd_font.h"
unsigned emu_lcd_cell_rows(const emu_gpio *g,unsigned column,unsigned row,uint8_t dots[11])
{
    static const unsigned offsets[]={0,0x40,0x14,0x54};
    unsigned address,ch,x,y;
    bool tall=(g->lcd_function&12)==4;
    unsigned rows=tall?11:8;
    memset(dots,0,11);
    if(column>=20 || row>=4 || (tall && row) || !(g->lcd_display&4)) return rows;
    address=offsets[row]+column;
    if(g->lcd_function&8) address=(address&0x40)+((address%0x40+g->lcd_shift)%40);
    else address=(address+g->lcd_shift)%80;
    ch=g->lcd_ddram[address];
    if(ch<16) {
        unsigned base=tall?((ch>>1)&3)*16:(ch&7)*8;
        memcpy(dots,g->lcd_cgram+base,tall?10:8);
    }
    else if(ch>=32 && ch<=126) {
        for(y=0;y<8;++y) for(x=0;x<5;++x)
            if(ascii[ch-32][x]&(1u<<y)) dots[y]|=(uint8_t)(16u>>x);
    } else {
        /* Visible missing-ROM marker, rather than a host-codepage substitute. */
        dots[0]=dots[6]=31; for(y=1;y<6;++y) dots[y]=17;
        if(ch==255) memset(dots,31,rows);
    }
    if(!g->lcd_cgram_mode && address==g->lcd_address) {
        /* Nominal 270 kHz LCD oscillator: 409.6ms * 250/270 per half cycle.
         * Phase follows virtual device time, so pause freezes blinking too. */
        if((g->lcd_display&1) && (g->now/UINT64_C(379259259))%2) memset(dots,31,rows);
        if(g->lcd_display&2) dots[rows-1]=31;
    }
    return rows;
}
void emu_lcd_cell(const emu_gpio *g,unsigned column,unsigned row,uint8_t dots[8])
{
    uint8_t full[11];
    (void)emu_lcd_cell_rows(g,column,row,full); memcpy(dots,full,8);
}
