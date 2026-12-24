#include "app_vera_gfx.h"
#include "app_platform_vera.h"

/* Position-only update: preserve image, visibility, size and palette. */
void app_vera_sprite_move(unsigned char index,unsigned int x,unsigned int y) {
    app_vera_set_vram_addr(APP_VERA_SPRITE_ATTR_ADDR+((unsigned long)index*8UL)+2UL,0x10);
    app_platform_vera_write_reg(3,(unsigned char)x);
    app_platform_vera_write_reg(3,(unsigned char)(x>>8));
    app_platform_vera_write_reg(3,(unsigned char)y);
    app_platform_vera_write_reg(3,(unsigned char)(y>>8));
}
