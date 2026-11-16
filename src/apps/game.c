#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_control.h"
#include "app_input.h"
#include "app_vera_gfx.h"
#include "app_platform_vera.h"

#define GAME_BITMAP_ADDR 0x10000UL
#define GAME_SPRITE_ADDR 0x1C100UL
#define GAME_SPRITE_SIZE 16u
#define GAME_SPRITE_FORMAT 0x51 /* 16x16, palette bank 1 */
#define GAME_KEY_STEP 4u
#define GAME_SPRITE_INDEX 0
#define GAME_WIDTH 320u
#define GAME_HEIGHT 240u

static app_vera_display_state_t game_saved_display;
static unsigned char game_bad_register, game_bad_expected, game_bad_actual;

static unsigned long game_read_address(void) {
    unsigned char low = app_platform_vera_read_reg(0);
    unsigned char middle = app_platform_vera_read_reg(1);
    unsigned char high = app_platform_vera_read_reg(2);

    return ((unsigned long)(high & 1) << 16) |
           ((unsigned long)middle << 8) | low;
}

static void game_print_address(unsigned long address) {
    app_put_hex8((unsigned char)(address >> 16));
    app_put_hex16((unsigned int)address);
}

static unsigned char game_check_video(unsigned int x, unsigned int y) {
    static const unsigned char regs[] = { 9, 10, 11, 13, 14, 15, 16, 17, 18, 19 };
    static const unsigned char values[] = { 0x51, 0x40, 0x40, 6, 0, 0x80, 0, 0, 0, 0 };
    static const unsigned char masks[] = { 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
    unsigned char sprite[8];
    unsigned char i, actual;

    app_platform_vera_write_reg(5, 0);
    for (i = 0; i < sizeof(regs); i++) {
        actual = app_platform_vera_read_reg(regs[i]);
        /* DC_VIDEO's field bit is read-only. Keep masking in the comparison:
         * the Z80 optimizer drops the store for conditional actual &= 0x7F. */
        if ((actual & masks[i]) != values[i]) {
            game_bad_register = regs[i];
            game_bad_expected = values[i];
            game_bad_actual = actual;
            return 0;
        }
    }
    sprite[0] = (unsigned char)(GAME_SPRITE_ADDR >> 5);
    sprite[1] = (unsigned char)((GAME_SPRITE_ADDR >> 13) & 15);
    sprite[2] = (unsigned char)x; sprite[3] = (unsigned char)(x >> 8);
    sprite[4] = (unsigned char)y; sprite[5] = (unsigned char)(y >> 8);
    sprite[6] = 0x0C; sprite[7] = GAME_SPRITE_FORMAT;
    for (i = 0; i < sizeof(sprite); i++) {
        actual = app_vera_read_vram_byte(APP_VERA_SPRITE_ATTR_ADDR + i);
        if (actual != sprite[i]) {
            game_bad_register = (unsigned char)(0x80 + i);
            game_bad_expected = sprite[i];
            game_bad_actual = actual;
            return 0;
        }
    }
    return 1;
}

static unsigned char game_load(const char* filename, unsigned long address,
                               unsigned int expected_size, unsigned char verify) {
#if defined(_Z80)
    unsigned char data[512];
#else
    static unsigned char data[512];
#endif
    unsigned char handle;
    unsigned int count;
    unsigned int total = 0;
    fat_status_t status;
    const char* error = 0;
    unsigned int i;
    unsigned char actual;
    unsigned char expected;
    unsigned long observed;

    app_puts("Loading ");
    app_puts(filename);
    app_puts("... ");
    if (app_file_open_read(filename, &handle) != FAT_OK) {
        app_puts("open failed\n");
        return 0;
    }
    for (;;) {
        if (app_control_poll_abort()) {
            error = "aborted";
            break;
        }
        status = app_file_read(handle, data, sizeof(data), &count);
        if (status != FAT_OK) {
            error = "read failed";
            break;
        }
        if (count == 0) {
            if (total != expected_size) error = "wrong asset size";
            break;
        }
        if (count > (unsigned int)(expected_size - total)) {
            error = "wrong asset size";
            break;
        }
        app_vera_set_vram_addr(address, 0x10);
        if (verify && (game_read_address() != address ||
            (app_platform_vera_read_reg(2) & 0xF8) != 0x10)) {
            error = "VRAM address/increment setup failed";
            break;
        }
        app_vera_write_vram(data, count);
        if (verify) {
            observed = game_read_address();
            if (observed != address + count) {
                app_puts("VRAM write counter expected $"); game_print_address(address + count);
                app_puts(" got $"); game_print_address(observed);
                error = " (counter mismatch)";
                break;
            }
            for (i = 0; i < count; i++) {
                actual = app_vera_read_vram_byte(address + i);
                if (actual != data[i]) {
                    /* Capture before console output changes DATA0's address. */
                    expected = data[i];
                    observed = game_read_address();
                    app_puts("VRAM mismatch at $");
                    game_print_address(address + i);
                    app_puts(" expected $"); app_put_hex8(expected);
                    app_puts(" got $"); app_put_hex8(actual);
                    app_puts("; read address expected $"); game_print_address(address + i);
                    app_puts(" got $"); game_print_address(observed);
                    error = " (verification failed)";
                    break;
                }
            }
            if (error != 0) break;
        }
        address += count;
        total = (unsigned int)(total + count);
        if ((total & 0x0FFFu) == 0) app_putc('.');
    }
    app_file_close(handle);
    app_puts(error != 0 ? error : "ok");
    app_putc('\n');
    return (unsigned char)(error == 0);
}

static void game_sprite(unsigned int x, unsigned int y, unsigned char enabled) {
    app_vera_sprite_set_format(GAME_SPRITE_INDEX, GAME_SPRITE_ADDR,
                               x, y, enabled, GAME_SPRITE_FORMAT);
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
    unsigned int x = 152;
    unsigned int y = 112;
    unsigned char running = 1;
    const char* bitmap_path;
    unsigned char verify = 0;
    unsigned char verify_failed = 0;
    unsigned char video_started = 0;
    unsigned char event_budget;

    argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    app_puts("GAME: bitmap/sprite/input demo\n");

    bitmap_path = "/GAMES/VBITMAP.BIN";
    if (argc >= 2) {
        if (app_strcmp(argv[1], "/verify") == 0) verify = 1;
        else bitmap_path = argv[1];
    }
    if (argc > 3 || (argc == 3 && (verify || app_strcmp(argv[2], "/verify") != 0))) {
        app_puts("Usage: GAME [bitmap.bin] [/verify]\n");
        return;
    }
    if (argc == 3) verify = 1;

    app_vera_save_display(&game_saved_display);
    app_puts("Move: WASD / SNES D-pad. Exit: Q / Start / Ctrl-C\n");
    if (!game_load(bitmap_path, GAME_BITMAP_ADDR, 38400u, verify) ||
        !game_load("/GAMES/GAME.SPR", GAME_SPRITE_ADDR, 128u, verify) ||
        !game_load("/GAMES/GAME.PAL", APP_VERA_PALETTE_ADDR, 64u, verify)) {
        goto done;
    }

    app_vera_set_bitmap_mode(GAME_BITMAP_ADDR);
    game_sprite(x, y, 1);
    video_started = 1;
    if (verify && !game_check_video(x, y)) {
        verify_failed = 1;
        goto done;
    }

    while (running) {
        /* A busy keyboard/controller queue must not starve sprite updates. */
        event_budget = 8;
        while (event_budget != 0 && app_input_poll(&event)) {
            event_budget--;
            if (app_control_event_is_abort(&event)) {
                running = 0;
                break;
            } else if (app_input_snes_state(&event, INPUT_ADAPTER_DEV_SNES1,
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
                    y = y >= GAME_KEY_STEP ? y - GAME_KEY_STEP : 0;
                    break;
                case 's':
                case 'S':
                    y = y + GAME_KEY_STEP <= GAME_HEIGHT - GAME_SPRITE_SIZE ?
                        y + GAME_KEY_STEP : GAME_HEIGHT - GAME_SPRITE_SIZE;
                    break;
                case 'a':
                case 'A':
                    x = x >= GAME_KEY_STEP ? x - GAME_KEY_STEP : 0;
                    break;
                case 'd':
                case 'D':
                    x = x + GAME_KEY_STEP <= GAME_WIDTH - GAME_SPRITE_SIZE ?
                        x + GAME_KEY_STEP : GAME_WIDTH - GAME_SPRITE_SIZE;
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
            if (y < GAME_HEIGHT - GAME_SPRITE_SIZE) y++;
        }
        if (snes_state & APP_SNES_LEFT) {
            if (x != 0) x--;
        }
        if (snes_state & APP_SNES_RIGHT) {
            if (x < GAME_WIDTH - GAME_SPRITE_SIZE) x++;
        }
        game_sprite(x, y, 1);
        if (verify && !game_check_video(x, y)) {
            verify_failed = 1;
            break;
        }
        game_delay();
    }

done:
    game_sprite(0, 0, 0);
    app_vera_restore_display(&game_saved_display);
    app_vera_set_text_mode();
    app_vera_clear();
    app_puts("GAME: returned to text console\n");
    if (verify_failed) {
        app_puts("Verify: reg/sprite-byte $"); app_put_hex8(game_bad_register);
        app_puts(" expected $"); app_put_hex8(game_bad_expected);
        app_puts(" got $"); app_put_hex8(game_bad_actual); app_putc('\n');
    } else if (verify && video_started) {
        app_puts("Verify: assets, mode and sprite readback OK\n");
    }
}
