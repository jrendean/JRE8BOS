#include "../utils/app_pcm.h"
#include "app_platform_vera.h"
void app_platform_vera_pcm_write(const unsigned char* data,unsigned char count) {
    while(count--) {
#if defined(JRE8BOS_APP) && defined(_6502)
        *((volatile unsigned char*)(APP_VERA_HOST_BASE+0x1D))=*data++;
#elif defined(JRE8BOS_APP) && defined(_Z80)
        z80_io_write_asm(((APP_VERA_HOST_BASE+0x1D)<<8)|*data++);
#else
        app_platform_vera_write_reg(0x1D,*data++);
#endif
    }
}
