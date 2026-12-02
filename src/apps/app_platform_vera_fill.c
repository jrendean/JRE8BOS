#include "app_platform_vera.h"

void app_platform_vera_fill_block(unsigned char value) {
    unsigned char n=0;
#if defined(JRE8BOS_APP) && defined(_Z80)
    unsigned int port_value=((APP_VERA_HOST_BASE+3U)<<8)|value;
    do { z80_io_write_asm(port_value); } while(++n);
#elif defined(JRE8BOS_APP) && defined(_6502)
    /* Constant, unindexed DATA0 stores avoid the indexed-store bus read. */
    do { *((volatile unsigned char*)(APP_VERA_HOST_BASE+3U))=value; } while(++n);
#else
    /* Portable backend, also used by the register-model fixtures. */
    do { app_platform_vera_write_reg(3,value); } while(++n);
#endif
}
