/* Portable reference transport; shared C already selected rows/addresses. */
#include "columns.h"
#include "app_platform_vera.h"
#ifdef _Z80
void rc_column_pair_rows(const rc_column_span* span) __z88dk_fastcall {
#else
void rc_column_pair_rows(const rc_column_span* span) {
#endif
    const uint8_t* p=span->pixels;
    uint8_t n=span->count;
    while(n--) {
        app_platform_vera_write_reg(3,*p);
        app_platform_vera_write_reg(4,*p);
        p+=rc_column_half?2:1;
    }
}
