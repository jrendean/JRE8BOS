#include "app_vera_gfx.h"
#include "app_platform_vera.h"
void app_vera_hide_app_sprites(unsigned char count) {
    if(count>4) count=4;
    while(count) {
        --count;
        app_vera_set_vram_addr(APP_VERA_SPRITE_ATTR_ADDR+6+(unsigned int)app_vera_app_sprite_index(count)*8,0x10);
        app_platform_vera_write_reg(3,0);
    }
}
