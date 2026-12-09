#include "games/raycast/columns.h"
#include "app_platform_vera.h"
uint8_t native_bytes[512];
volatile uint8_t native_finished;
void transient_main(void) {
    uint16_t i;
    uint8_t col;
    uint8_t* pixels=native_bytes+(uint8_t)(0xF0-(uint8_t)(uint16_t)native_bytes);
    for(i=0;i<512;++i) native_bytes[i]=0xCD;
    for(i=0;i<144;++i) pixels[i]=(uint8_t)(i^0x5A);
#ifdef RC_COLUMNS_HALF_PROBE
    rc_column_half=1;
#endif
    app_platform_vera_write_reg(5,1);
    app_platform_vera_write_reg(0,0x45);
    app_platform_vera_write_reg(1,0x23);
    app_platform_vera_write_reg(2,0x71);
    app_platform_vera_write_reg(5,0);
    rc_columns_capture();
    for(col=0;col<80;++col) rc_column_write(pixels,col);
    rc_columns_restore();
    native_finished=1;
    for(;;) {}
}
