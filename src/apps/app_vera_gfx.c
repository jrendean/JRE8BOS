#include "app_common.h"
#include "app_control.h"
#include "app_platform_vera.h"
#include "app_vera_gfx.h"

#define VERA_ADDR_L 0x00
#define VERA_ADDR_M 0x01
#define VERA_ADDR_H 0x02
#define VERA_DATA0  0x03
#define VERA_CTRL   0x05
#define VERA_DC_VIDEO 0x09
#define VERA_L0_CONFIG 0x0D
#define VERA_L0_MAPBASE 0x0E
#define VERA_L0_TILEBASE 0x0F
#define VERA_ADDR_INC_1 0x10
#define VERA_VIDEO_TEXT 0x11
#define VERA_VIDEO_SPRITES 0x40

#ifndef APP_VERA_TRANSFER_ONLY
void app_vera_save_display(app_vera_display_state_t* state) {
    unsigned int i;

    app_platform_vera_write_reg(VERA_CTRL, 0);
    for (i = 0; i < sizeof(state->registers); i++) {
        state->registers[i] = app_platform_vera_read_reg((unsigned char)(0x09 + i));
    }
    for (i = 0; i < sizeof(state->palette); i++) {
        state->palette[i] = app_vera_read_vram_byte(APP_VERA_PALETTE_ADDR + i);
    }
}

void app_vera_restore_display(const app_vera_display_state_t* state) {
    unsigned char i;

    app_vera_set_vram_addr(APP_VERA_PALETTE_ADDR, VERA_ADDR_INC_1);
    app_vera_write_vram(state->palette, sizeof(state->palette));
    /* Restore layer geometry before re-enabling the caller's display. */
    for (i = 1; i < sizeof(state->registers); i++) {
        app_platform_vera_write_reg((unsigned char)(0x09 + i), state->registers[i]);
    }
    app_platform_vera_write_reg(VERA_DC_VIDEO, state->registers[0]);
}

#endif
#ifndef APP_VERA_TRANSFER_ONLY
void app_vera_set_bitmap_mode(unsigned long address) {
    app_platform_vera_write_reg(VERA_CTRL, 0);
    app_platform_vera_write_reg(VERA_DC_VIDEO, (unsigned char)(VERA_VIDEO_TEXT | VERA_VIDEO_SPRITES));
    app_platform_vera_write_reg(0x0A, 0x40);
    app_platform_vera_write_reg(0x0B, 0x40);
    app_platform_vera_write_reg(VERA_L0_CONFIG, 0x06);
    app_platform_vera_write_reg(VERA_L0_MAPBASE, 0x00);
    app_platform_vera_write_reg(VERA_L0_TILEBASE, (unsigned char)((address >> 9) & 0xFC));
    app_platform_vera_write_reg(0x10, 0);
    app_platform_vera_write_reg(0x11, 0);
    app_platform_vera_write_reg(0x12, 0);
    app_platform_vera_write_reg(0x13, 0);
}

void app_vera_set_text_mode(void) {
    app_platform_vera_write_reg(VERA_CTRL, 0);
    app_platform_vera_write_reg(VERA_DC_VIDEO, VERA_VIDEO_TEXT);
    app_platform_vera_write_reg(0x0A, 0x80);
    app_platform_vera_write_reg(0x0B, 0x40);
    app_platform_vera_write_reg(VERA_L0_CONFIG, 0x60);
    app_platform_vera_write_reg(VERA_L0_MAPBASE, 0x00);
    app_platform_vera_write_reg(VERA_L0_TILEBASE, 0x78);
    app_platform_vera_write_reg(0x10, 0);
    app_platform_vera_write_reg(0x11, 0);
    app_platform_vera_write_reg(0x12, 0);
    app_platform_vera_write_reg(0x13, 0);
    /* Match the ROM console's $0F pair: black and soft white ($BBB). */
    app_vera_set_vram_addr(APP_VERA_PALETTE_ADDR, VERA_ADDR_INC_1);
    app_platform_vera_write_reg(VERA_DATA0, 0);
    app_platform_vera_write_reg(VERA_DATA0, 0);
    app_vera_set_vram_addr(APP_VERA_PALETTE_ADDR + 30UL, VERA_ADDR_INC_1);
    app_platform_vera_write_reg(VERA_DATA0, 0xBB);
    app_platform_vera_write_reg(VERA_DATA0, 0x0B);
}

void app_vera_enable_sprites(void) {
    unsigned char video;

    app_platform_vera_write_reg(VERA_CTRL, 0);
    video = app_platform_vera_read_reg(VERA_DC_VIDEO);
    app_platform_vera_write_reg(VERA_DC_VIDEO, (unsigned char)(video | VERA_VIDEO_SPRITES));
}

#endif
