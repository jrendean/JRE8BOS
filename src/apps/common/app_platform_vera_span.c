#include "app_platform_vera.h"
/* Bounded DATA0 bulk transport, separate from the 256-byte clear helper so
 * small overlay consumers do not link an unused span routine. Both use the
 * same bus transports and unindexed 6502 store policy. Count zero is a no-op. */
void app_platform_vera_fill_span(unsigned char value,unsigned char count) {
#if defined(JRE8BOS_APP) && defined(_Z80)
    unsigned int port_value=((APP_VERA_HOST_BASE+3U)<<8)|value;
    while(count--) z80_io_write_asm(port_value);
#elif defined(JRE8BOS_APP) && defined(_6502)
    while(count--) *((volatile unsigned char*)(APP_VERA_HOST_BASE+3U))=value;
#else
    while(count--) app_platform_vera_write_reg(3,value);
#endif
}
