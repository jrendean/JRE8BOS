#include "app_common.h"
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

void app_vera_set_vram_addr(unsigned long address, unsigned char increment) {
    app_platform_vera_write_reg(VERA_CTRL, 0);
    app_platform_vera_write_reg(VERA_ADDR_L, (unsigned char)address);
    app_platform_vera_write_reg(VERA_ADDR_M, (unsigned char)(address >> 8));
    app_platform_vera_write_reg(VERA_ADDR_H,
                                (unsigned char)(increment | ((address >> 16) & 1)));
}

void app_vera_write_vram(const unsigned char* data, unsigned int length) {
    unsigned int i;

    for (i = 0; i < length; i++) {
        app_platform_vera_write_reg(VERA_DATA0, data[i]);
    }
}

void app_vera_set_bitmap_mode(unsigned long address) {
    app_platform_vera_write_reg(VERA_CTRL, 0);
    app_platform_vera_write_reg(VERA_DC_VIDEO, (unsigned char)(VERA_VIDEO_TEXT | VERA_VIDEO_SPRITES));
    app_platform_vera_write_reg(VERA_L0_CONFIG, 0x06);
    app_platform_vera_write_reg(VERA_L0_MAPBASE, 0x00);
    app_platform_vera_write_reg(VERA_L0_TILEBASE, (unsigned char)((address >> 9) & 0xFC));
}

void app_vera_set_text_mode(void) {
    app_platform_vera_write_reg(VERA_CTRL, 0);
    app_platform_vera_write_reg(VERA_DC_VIDEO, VERA_VIDEO_TEXT);
    app_platform_vera_write_reg(VERA_L0_CONFIG, 0x60);
    app_platform_vera_write_reg(VERA_L0_MAPBASE, 0x00);
    app_platform_vera_write_reg(VERA_L0_TILEBASE, 0x78);
}

void app_vera_enable_sprites(void) {
    unsigned char video;

    app_platform_vera_write_reg(VERA_CTRL, 0);
    video = app_platform_vera_read_reg(VERA_DC_VIDEO);
    app_platform_vera_write_reg(VERA_DC_VIDEO, (unsigned char)(video | VERA_VIDEO_SPRITES));
}

void app_vera_sprite_set(unsigned char index, unsigned long image_addr,
                         unsigned int x, unsigned int y, unsigned char enabled) {
    unsigned long attr = APP_VERA_SPRITE_ATTR_ADDR + ((unsigned long)index * 8UL);

    app_vera_set_vram_addr(attr, VERA_ADDR_INC_1);
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)(image_addr >> 5));
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)((image_addr >> 13) & 0x0F));
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)x);
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)(x >> 8));
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)y);
    app_platform_vera_write_reg(VERA_DATA0, (unsigned char)(y >> 8));
    app_platform_vera_write_reg(VERA_DATA0, enabled ? 0x0C : 0x00);
    app_platform_vera_write_reg(VERA_DATA0, 0x00);
}

unsigned char app_vera_upload_object(unsigned char object_id, unsigned long address) {
#if defined(_Z80)
    unsigned char buffer[256];
#else
    static unsigned char buffer[256];
#endif
    memory_bank_object_info_t object;
    unsigned int offset = 0;
    unsigned int count;
    unsigned int request;

    if (app_mem_bank_object_get(object_id, &object) != MEMORY_BANK_OK ||
        (object.size != 0 && (address > APP_VERA_VRAM_MAX ||
         ((unsigned long)object.size - 1UL) > (APP_VERA_VRAM_MAX - address)))) {
        return 0;
    }
    while (offset < object.size) {
        request = (unsigned int)(object.size - offset);
        if (request > sizeof(buffer)) {
            request = sizeof(buffer);
        }
        if (app_mem_bank_object_read(object_id, offset, buffer, request, &count) != MEMORY_BANK_OK ||
            count == 0) {
            return 0;
        }
        app_vera_set_vram_addr(address, VERA_ADDR_INC_1);
        app_vera_write_vram(buffer, count);
        offset = (unsigned int)(offset + count);
        address += count;
    }
    return 1;
}
