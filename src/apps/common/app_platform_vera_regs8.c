#include "app_platform_vera.h"
/* Portable reference for the optional bounded platform transport. */
void app_platform_vera_write_regs8(const unsigned char* pairs)
#ifdef _Z80
__z88dk_fastcall
#endif
{
    unsigned char i;
    for(i=0;i<8;++i) app_platform_vera_write_reg(pairs[i*2],pairs[i*2+1]);
}
