#include "app_platform_vera.h"
#include "app_vera_gfx.h"
#define VERA_ADDR_L 0
#define VERA_ADDR_M 1
#define VERA_ADDR_H 2
#define VERA_DATA0 3
#define VERA_CTRL 5
#define VERA_ADDR_INC_1 0x10
void app_vera_set_vram_addr(unsigned long address, unsigned char increment) {
    app_platform_vera_write_reg(VERA_CTRL, 0);
#ifdef APP_VERA_NATIVE_ADDRESS
    app_platform_vera_write_address((unsigned int)address,
                                    (unsigned char)(increment | ((address >> 16) & 1)));
#else
    app_platform_vera_write_reg(VERA_ADDR_L, (unsigned char)address);
    app_platform_vera_write_reg(VERA_ADDR_M, (unsigned char)(address >> 8));
    app_platform_vera_write_reg(VERA_ADDR_H,
                                (unsigned char)(increment | ((address >> 16) & 1)));
#endif
}

void app_vera_write_vram(const unsigned char* data, unsigned int length) {
    unsigned int i;

    for (i = 0; i < length; i++) {
        app_platform_vera_write_reg(VERA_DATA0, data[i]);
    }
}

#if !defined(APP_VERA_TRANSFER_ONLY) || defined(APP_VERA_READ)
unsigned char app_vera_read_vram_byte(unsigned long address) {
    /* Z80 hardware can read the addressed byte correctly while DATA0 reads
     * leave the counter unchanged. Do not rely on read auto-increment. */
    app_vera_set_vram_addr(address, 0);
    return app_platform_vera_read_reg(VERA_DATA0);
}
#endif

