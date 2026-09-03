#include "app_common.h"
#include "app_input.h"
#include "app_resource.h"
#include "app_vera_gfx.h"

#define GAME_BITMAP_ADDR 0x10000UL
#define GAME_SPRITE_ADDR 0x1C000UL
#define GAME_SPRITE_INDEX 0
#define GAME_WIDTH 320u
#define GAME_HEIGHT 240u

static unsigned char game_load(const char* filename, unsigned char* object_id) {
    app_resource_status_t status;

    app_puts("Loading ");
    app_puts(filename);
    app_puts("... ");
    status = app_resource_load_file(filename, object_id);
    if (status != APP_RESOURCE_OK) {
        app_puts(app_resource_status_text(status));
        app_putc('\n');
        return 0;
    }
    app_puts("ok\n");
    return 1;
}

static unsigned char game_upload(unsigned char object_id, unsigned long address) {
    if (!app_vera_upload_object(object_id, address)) {
        app_puts("VERA upload failed\n");
        return 0;
    }
    return 1;
}

static void game_delay(void) {
    volatile unsigned int i;

    for (i = 0; i != 2400u; i++) {
    }
}

void transient_main(void) {
    os_input_event_t event;
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc;
    unsigned int snes_state = 0;
    unsigned int x = 156;
    unsigned int y = 116;
    unsigned char bitmap_id;
    unsigned char palette_id;
    unsigned char sprite_id;
    unsigned char running = 1;

    bitmap_id = 0xFF;
    palette_id = 0xFF;
    sprite_id = 0xFF;
    argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    if (argc != 2) {
        app_puts("Usage: GAME bitmap.bin\n");
        return;
    }

    if (!game_load(argv[1], &bitmap_id) ||
        !game_load("GAMES/GAME.PAL", &palette_id) ||
        !game_load("GAMES/GAME.SPR", &sprite_id) ||
        !game_upload(palette_id, APP_VERA_PALETTE_ADDR) ||
        !game_upload(bitmap_id, GAME_BITMAP_ADDR) ||
        !game_upload(sprite_id, GAME_SPRITE_ADDR)) {
        goto done;
    }

    app_vera_set_bitmap_mode(GAME_BITMAP_ADDR);
    app_vera_enable_sprites();
    app_vera_sprite_set(GAME_SPRITE_INDEX, GAME_SPRITE_ADDR, x, y, 1);

    while (running) {
        while (app_input_poll(&event)) {
            if (app_input_snes_state(&event, INPUT_ADAPTER_DEV_SNES1,
                                     &snes_state)) {
                if (snes_state & APP_SNES_START) {
                    running = 0;
                }
            } else if (event.type == INPUT_ADAPTER_MSG_KEY_CHAR) {
                switch (event.value_lo) {
                case 'q':
                case 'Q':
                    running = 0;
                    break;
                case 'w':
                case 'W':
                    if (y != 0) y--;
                    break;
                case 's':
                case 'S':
                    if (y < GAME_HEIGHT - 8u) y++;
                    break;
                case 'a':
                case 'A':
                    if (x != 0) x--;
                    break;
                case 'd':
                case 'D':
                    if (x < GAME_WIDTH - 8u) x++;
                    break;
                default:
                    break;
                }
            }
        }

        if (snes_state & APP_SNES_UP) {
            if (y != 0) y--;
        }
        if (snes_state & APP_SNES_DOWN) {
            if (y < GAME_HEIGHT - 8u) y++;
        }
        if (snes_state & APP_SNES_LEFT) {
            if (x != 0) x--;
        }
        if (snes_state & APP_SNES_RIGHT) {
            if (x < GAME_WIDTH - 8u) x++;
        }
        app_vera_sprite_set(GAME_SPRITE_INDEX, GAME_SPRITE_ADDR, x, y, 1);
        game_delay();
    }

done:
    app_vera_sprite_set(GAME_SPRITE_INDEX, GAME_SPRITE_ADDR, 0, 0, 0);
    app_vera_set_text_mode();
    app_vera_clear();
    if (sprite_id != 0xFF) app_resource_release(sprite_id);
    if (palette_id != 0xFF) app_resource_release(palette_id);
    if (bitmap_id != 0xFF) app_resource_release(bitmap_id);
}
