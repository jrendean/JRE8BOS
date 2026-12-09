#include "columns.h"
#include "app_platform_vera.h"
#include "app_vera_gfx.h"
static uint8_t saved_data1[3];
uint8_t rc_column_half;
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
    uint16_t address=0x1400u+(uint16_t)column*2;
    uint8_t increment=rc_column_half?0xE1:0xD1;
    /* Register/port policy stays shared C; private assembly only transports
     * an already composed column to the two independently incrementing ports. */
    app_platform_vera_write_reg(5,0);
    app_platform_vera_write_address(address,increment);
    app_platform_vera_write_reg(5,1);
    app_platform_vera_write_address(address+1,increment);
    app_platform_vera_write_reg(5,0);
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
