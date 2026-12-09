#include "columns.h"
#include "app_platform_vera.h"
#ifdef _Z80
void rc_column_pair_span(const uint8_t* pixels) __z88dk_fastcall {
#else
void rc_column_pair_span(const uint8_t* pixels) {
#endif
    uint8_t i;
    for(i=0;i<144;i+=rc_column_half?2:1) {
        app_platform_vera_write_reg(3,pixels[i]);
        app_platform_vera_write_reg(4,pixels[i]);
    }
}
