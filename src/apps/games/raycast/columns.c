#include "columns.h"
#include "app_platform_vera.h"
#include "app_vera_gfx.h"
static uint8_t saved_data1[3];
#ifdef RC_COLUMN_REGS8
/* Register indices and CTRL values never change. Mutable address/increment
 * fields are reset or assigned before use, including cached COM launches. */
static uint8_t address_pairs[16]={0,0,1,0x14,2,0xD1,5,1,0,1,1,0x14,2,0xD1,5,0};
#endif
void rc_columns_begin(void) {
    app_platform_vera_write_reg(5,0);
#ifdef RC_COLUMN_REGS8
    /* One shared policy for both address ports. Only low bytes change per
     * column; mode is stable until the whole render batch has completed. */
    address_pairs[3]=address_pairs[11]=0x14;
    address_pairs[5]=address_pairs[13]=rc_column_half?0xE1:0xD1;
#endif
}
void rc_columns_capture(void) {
    app_platform_vera_write_reg(5,1);
    saved_data1[0]=app_platform_vera_read_reg(0);
    saved_data1[1]=app_platform_vera_read_reg(1);
    saved_data1[2]=app_platform_vera_read_reg(2);
    app_platform_vera_write_reg(5,0);
}
void rc_columns_restore(void) {
    app_platform_vera_write_reg(5,1);
    app_platform_vera_write_address((uint16_t)saved_data1[0]|((uint16_t)saved_data1[1]<<8),saved_data1[2]);
    app_platform_vera_write_reg(5,0);
}
void rc_column_write(const uint8_t* pixels,uint8_t column) {
#ifdef RC_PAIRED_COLUMNS
#ifdef RC_COLUMN_REGS8
    uint8_t low=(uint8_t)(column*2);
    address_pairs[1]=low;address_pairs[9]=low+1;
    app_platform_vera_write_regs8(address_pairs);
#else
    uint16_t address=0x1400u+(uint16_t)column*2;
    uint8_t increment=rc_column_half?0xE1:0xD1;
    /* Register/port policy stays shared C; private assembly only transports
     * an already composed column to the two independently incrementing ports. */
    app_platform_vera_write_address(address,increment);
    app_platform_vera_write_reg(5,1);
    app_platform_vera_write_address(address+1,increment);
    app_platform_vera_write_reg(5,0);
#endif
    rc_column_pair_span(pixels);
#else
    uint8_t pass,i;
    for(pass=0;pass<2;++pass) {
        app_vera_set_vram_addr(0x11400UL+(uint16_t)column*2+pass,rc_column_half?0xE0:0xD0);
        if(rc_column_half) for(i=0;i<144;i+=2) app_platform_vera_write_reg(3,pixels[i]);
        else app_platform_vera_write_span(pixels,144);
    }
#endif
}
#ifdef RC_COLUMN_ROWS
void rc_column_write_rows(const uint8_t* pixels,uint8_t column,uint8_t row,uint8_t count) {
    uint16_t address;
    static rc_column_span span;
    if(!count || row>=144 || column>=80) return;
    if(count>144-row) count=144-row;
    if(!row && count==144) {rc_column_write(pixels,column);return;}
    if(rc_column_half && (row&1)) {++row;--count;}
    if(!count) return;
    address=0x1400u+((uint16_t)row<<7)+((uint16_t)row<<5)+(uint16_t)column*2;
#ifdef RC_COLUMN_REGS8
    address_pairs[1]=(uint8_t)address;address_pairs[3]=(uint8_t)(address>>8);
    ++address;
    address_pairs[9]=(uint8_t)address;address_pairs[11]=(uint8_t)(address>>8);
    app_platform_vera_write_regs8(address_pairs);
    /* The ordinary full-column fast path only changes low address bytes. */
    address_pairs[3]=address_pairs[11]=0x14;
#else
    app_platform_vera_write_address(address,rc_column_half?0xE1:0xD1);
    app_platform_vera_write_reg(5,1);
    app_platform_vera_write_address(address+1,rc_column_half?0xE1:0xD1);
    app_platform_vera_write_reg(5,0);
#endif
    span.pixels=pixels+row;span.count=rc_column_half?(count+1)>>1:count;
    rc_column_pair_rows(&span);
}
#endif
