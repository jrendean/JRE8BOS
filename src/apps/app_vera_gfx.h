#ifndef APP_VERA_GFX_H
#define APP_VERA_GFX_H

#include "memory_control.h"

#define APP_VERA_VRAM_MAX 0x1FFFFUL
#define APP_VERA_PALETTE_ADDR 0x1FA00UL
#define APP_VERA_SPRITE_ATTR_ADDR 0x1FC00UL

void app_vera_set_vram_addr(unsigned long address, unsigned char increment);
void app_vera_write_vram(const unsigned char* data, unsigned int length);
void app_vera_set_bitmap_mode(unsigned long address);
void app_vera_set_text_mode(void);
void app_vera_enable_sprites(void);
void app_vera_sprite_set(unsigned char index, unsigned long image_addr,
                         unsigned int x, unsigned int y, unsigned char enabled);
unsigned char app_vera_upload_object(unsigned char object_id, unsigned long address);

#endif
