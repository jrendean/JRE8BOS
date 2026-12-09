#include "app_platform_vera.h"
/* Portable raw three-register transport. CTRL/address-port policy belongs to
 * app_vera_set_vram_addr; address_high already contains bank/increment bits. */
void app_platform_vera_write_address(unsigned int low,unsigned char high) {
    app_platform_vera_write_reg(0,(unsigned char)low);
    app_platform_vera_write_reg(1,(unsigned char)(low>>8));
    app_platform_vera_write_reg(2,high);
}
