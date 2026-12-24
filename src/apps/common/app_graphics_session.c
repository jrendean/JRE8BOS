#include "app_common.h"
#include "app_platform_vera.h"
#include "app_graphics_session.h"
#include "app_vera_audio.h"

unsigned char app_graphics_asset_range(unsigned long address, unsigned int length) {
    unsigned long end;
    if (!length || address > APP_VERA_VRAM_MAX) return 0;
    end = address + length;
    if (end > 0x1F9C0UL) return 0; /* PSG/palette/sprite control regions. */
    if (address < 0x4000UL) return 0; /* Full 128x64 console map. */
    if (address < 0x0F800UL && end > 0x0F000UL) return 0; /* CP437 font. */
    if (address < 0x1C040UL && end > 0x1C020UL) return 0; /* Shell cursor. */
    return 1;
}
static void hide_sprites(unsigned char count) {
    while(count) { --count; app_vera_sprite_set(app_vera_app_sprite_index(count),0,0,0,0); }
}
unsigned char app_graphics_capture(app_graphics_session_t* s, unsigned char flags) {
    unsigned char i;
    if (s->captured) return 0;
    app_vera_save_display(&s->display);
    app_platform_vera_write_reg(5, 2);
    for (i = 0; i < 4; ++i) s->viewport[i] = app_platform_vera_read_reg((unsigned char)(9+i));
    app_platform_vera_write_reg(5, 0);
    s->owns_psg = (unsigned char)(flags&APP_GRAPHICS_OWN_PSG);
    s->sprite_count = flags&APP_GRAPHICS_FOUR_SPRITES?4:1;
    if(flags&APP_GRAPHICS_FOUR_SPRITES) hide_sprites(4);
    s->captured = 1;
    return 1;
}
void app_graphics_restore(app_graphics_session_t* s) {
    unsigned char i;
    if (!s->captured) return;
    if (s->owns_psg) app_vera_psg_stop_all();
    hide_sprites(s->sprite_count);
    app_vera_restore_display(&s->display);
    app_platform_vera_write_reg(5, 2);
    for (i = 0; i < 4; ++i) app_platform_vera_write_reg((unsigned char)(9+i),s->viewport[i]);
    app_vera_set_text_mode();
    app_vera_clear();
    s->captured = 0;
}
void app_graphics_recover_console(void) {
    app_vera_psg_stop_all(); hide_sprites(4);
    app_platform_vera_write_reg(5,2);
    app_platform_vera_write_reg(9,0); app_platform_vera_write_reg(10,160);
    app_platform_vera_write_reg(11,0); app_platform_vera_write_reg(12,240);
    app_vera_set_text_mode(); app_vera_clear();
}
