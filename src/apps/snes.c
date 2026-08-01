#include "app_common.h"
#include "app_platform_snes.h"
#include "driver_snes_controller.h"

typedef struct {
    unsigned int mask;
    const char* name;
} snes_button_name_t;

static const snes_button_name_t snes_buttons[] = {
    { SNES_BUTTON_B, "B" },
    { SNES_BUTTON_Y, "Y" },
    { SNES_BUTTON_SELECT, "SELECT" },
    { SNES_BUTTON_START, "START" },
    { SNES_BUTTON_UP, "UP" },
    { SNES_BUTTON_DOWN, "DOWN" },
    { SNES_BUTTON_LEFT, "LEFT" },
    { SNES_BUTTON_RIGHT, "RIGHT" },
    { SNES_BUTTON_A, "A" },
    { SNES_BUTTON_X, "X" },
    { SNES_BUTTON_L, "L" },
    { SNES_BUTTON_R, "R" }
};

static void snes_print_buttons(unsigned int buttons) {
    unsigned char i;
    unsigned char any = 0;

    app_puts("SNES ");
    app_putc('$');
    app_put_hex16(buttons);
    app_puts(" ");

    for (i = 0; i < sizeof(snes_buttons) / sizeof(snes_buttons[0]); i++) {
        if ((buttons & snes_buttons[i].mask) != 0) {
            if (any) {
                app_putc(',');
            }
            app_puts(snes_buttons[i].name);
            any = 1;
        }
    }

    if (!any) {
        app_puts("none");
    }
    app_putc('\n');
}

static void snes_delay(void) {
    volatile unsigned int delay;

    for (delay = 0; delay < 0x4000; delay++) {
    }
}

static void snes_watch(unsigned char count) {
    unsigned int buttons;
    unsigned char i;

    for (i = 0; i < count; i++) {
        buttons = app_platform_snes_read_buttons();
        snes_print_buttons(buttons);
        snes_delay();
    }
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    app_platform_snes_init();

    if (argc == 1) {
        snes_print_buttons(app_platform_snes_read_buttons());
        return;
    }

    if ((argc == 2 || argc == 3) && app_strcmp(argv[1], "watch") == 0) {
        unsigned char count = 20;

        if (argc == 3 && !app_parse_number_u8_arg(argv[2], &count)) {
            app_puts("SNES: count\n");
            return;
        }
        snes_watch(count);
        return;
    }

    app_puts("Usage: snes [watch [count]]\n");
}
