#ifndef APP_VERA_GFX_H
#define APP_VERA_GFX_H

#include "memory_control.h"

#define APP_VERA_VRAM_MAX 0x1FFFFUL
#define APP_VERA_PALETTE_ADDR 0x1FA00UL
#define APP_VERA_SPRITE_ATTR_ADDR 0x1FC00UL

/* App-linked capture contract: all units use the same prefix count. A caller
 * selecting fewer colors must modify only that palette prefix. */
#ifndef APP_VERA_SAVE_COLORS
#define APP_VERA_SAVE_COLORS 256
#endif
#if APP_VERA_SAVE_COLORS < 16 || APP_VERA_SAVE_COLORS > 256
#error Invalid captured palette prefix
#endif

typedef struct {
    unsigned char registers[11]; /* DCSEL 0: $09-$13, including scale/scroll. */
    unsigned char palette[APP_VERA_SAVE_COLORS*2];
} app_vera_display_state_t;

void app_vera_save_display(app_vera_display_state_t* state);
void app_vera_restore_display(const app_vera_display_state_t* state);

void app_vera_set_vram_addr(unsigned long address, unsigned char increment);
/* Address each read explicitly; some host buses do not advance on DATA0 reads. */
unsigned char app_vera_read_vram_byte(unsigned long address);
void app_vera_write_vram(const unsigned char* data, unsigned int length);
void app_vera_set_bitmap_mode(unsigned long address);
void app_vera_set_text_mode(void);
void app_vera_enable_sprites(void);
/* Raw transport helpers: caller validates hardware sprite indices 0..127,
 * 32-byte-aligned image addresses and the intended VRAM layout. They do not
 * allocate/lease sprites or restore a session. Use the SDK session/loader for
 * ownership and checked resource input; native games may retain direct control. */
/* Four app slots map to hardware 0,2,3,4; hardware 1 is the OS cursor. */
unsigned char app_vera_app_sprite_index(unsigned char slot);
/* Position only; image, visibility, size/palette attributes remain unchanged. */
void app_vera_sprite_move(unsigned char index,unsigned int x,unsigned int y);
/* Disable up to four leased app slots without changing their image/position;
 * hardware sprite one is reserved for the OS cursor. */
void app_vera_hide_app_sprites(unsigned char count);
void app_vera_sprite_set(unsigned char index, unsigned long image_addr,
                         unsigned int x, unsigned int y, unsigned char enabled);
void app_vera_sprite_set_format(unsigned char index, unsigned long image_addr,
                                unsigned int x, unsigned int y,
                                unsigned char enabled, unsigned char size_palette);
unsigned char app_vera_upload_object(unsigned char object_id, unsigned long address);

#endif
