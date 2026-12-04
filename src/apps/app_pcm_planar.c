#include "app_pcm.h"
#include "app_platform_vera.h"
/* Portable reference transport; native builds may select a measured backend.
 * No FIFO policy here: the caller owns space for both bytes of every frame. */
void app_platform_vera_pcm_write_planar(const unsigned char* data,unsigned char count) {
    const unsigned char* right=data+count;
    while(count--) {
        app_platform_vera_write_reg(0x1D,*data++);
        app_platform_vera_write_reg(0x1D,*right++);
    }
}
