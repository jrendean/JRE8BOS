#include "app_platform_vera.h"
#include "app_vera_gfx.h"
#define VERA_ADDR_L 0
#define VERA_ADDR_M 1
#define VERA_ADDR_H 2
#define VERA_DATA0 3
#define VERA_CTRL 5
#define VERA_ADDR_INC_1 0x10
#ifndef APP_VERA_TRANSFER_ONLY
unsigned char app_vera_app_sprite_index(unsigned char slot) { return slot?(unsigned char)(slot+1):0; }
void app_vera_sprite_set(unsigned char index, unsigned long image_addr,
                         unsigned int x, unsigned int y, unsigned char enabled) {
    app_vera_sprite_set_format(index, image_addr, x, y, enabled, 0);
}

void app_vera_sprite_set_format(unsigned char index, unsigned long image_addr,
                                unsigned int x, unsigned int y,
                                unsigned char enabled, unsigned char size_palette) {
    unsigned long attr = APP_VERA_SPRITE_ATTR_ADDR + ((unsigned long)index * 8UL);

    app_vera_set_vram_addr(attr, VERA_ADDR_INC_1);
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)(image_addr >> 5));
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)((image_addr >> 13) & 0x0F));
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)x);
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)(x >> 8));
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)y);
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)(y >> 8));
    app_platform_vera_write_reg(VERA_DATA0, enabled ? 0x0C : 0x00);
    app_platform_vera_write_reg(VERA_DATA0, size_palette);
}

#endif
