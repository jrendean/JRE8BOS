#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_control.h"
#include "app_platform_adapter_host.h"
#include "driver_input_adapter.h"

#define INPUT_FILTER_ALL   0
#define INPUT_FILTER_CHARS 1
#define INPUT_FILTER_SNES  2
#define INPUT_FILTER_MOUSE 3

#define INPUT_SNES_BUTTON_B      0x0001
#define INPUT_SNES_BUTTON_Y      0x0002
#define INPUT_SNES_BUTTON_SELECT 0x0004
#define INPUT_SNES_BUTTON_START  0x0008
#define INPUT_SNES_BUTTON_UP     0x0010
#define INPUT_SNES_BUTTON_DOWN   0x0020
#define INPUT_SNES_BUTTON_LEFT   0x0040
#define INPUT_SNES_BUTTON_RIGHT  0x0080
#define INPUT_SNES_BUTTON_A      0x0100
#define INPUT_SNES_BUTTON_X      0x0200
#define INPUT_SNES_BUTTON_L      0x0400
#define INPUT_SNES_BUTTON_R      0x0800

typedef struct {
    unsigned int mask;
    const char* name;
} input_snes_button_name_t;

static const input_snes_button_name_t input_snes_buttons[] = {
    { INPUT_SNES_BUTTON_B, "B" },
    { INPUT_SNES_BUTTON_Y, "Y" },
    { INPUT_SNES_BUTTON_SELECT, "SELECT" },
    { INPUT_SNES_BUTTON_START, "START" },
    { INPUT_SNES_BUTTON_UP, "UP" },
    { INPUT_SNES_BUTTON_DOWN, "DOWN" },
    { INPUT_SNES_BUTTON_LEFT, "LEFT" },
    { INPUT_SNES_BUTTON_RIGHT, "RIGHT" },
    { INPUT_SNES_BUTTON_A, "A" },
    { INPUT_SNES_BUTTON_X, "X" },
    { INPUT_SNES_BUTTON_L, "L" },
    { INPUT_SNES_BUTTON_R, "R" }
};

static void input_print_message_type(unsigned char type) {
    if (type == INPUT_ADAPTER_MSG_NONE) {
        app_puts("none");
    } else if (type == INPUT_ADAPTER_MSG_KEY_DOWN) {
        app_puts("key down");
    } else if (type == INPUT_ADAPTER_MSG_KEY_UP) {
        app_puts("key up");
    } else if (type == INPUT_ADAPTER_MSG_KEY_CHAR) {
        app_puts("char");
    } else if (type == INPUT_ADAPTER_MSG_KEY_NAV) {
        app_puts("key nav");
    } else if (type == INPUT_ADAPTER_MSG_SNES_STATE) {
        app_puts("snes");
    } else if (type == INPUT_ADAPTER_MSG_MOUSE_MOVE) {
        app_puts("mouse move");
    } else if (type == INPUT_ADAPTER_MSG_MOUSE_BTN) {
        app_puts("mouse btn");
    } else if (type == INPUT_ADAPTER_MSG_MOUSE_WHEEL) {
        app_puts("mouse wheel");
    } else if (type == INPUT_ADAPTER_MSG_STATUS) {
        app_puts("status");
    } else {
        app_puts("type $");
        app_put_hex8(type);
    }
}

static void input_print_char(unsigned char value) {
    if (value == '\r') {
        app_puts(" <CR>");
    } else if (value == 3) {
        app_puts(" <Ctrl-C>");
    } else if (value == '\b') {
        app_puts(" <BS>");
    } else if (value == 0x7F) {
        app_puts(" <DEL>");
    } else if (value == 0x1B) {
        app_puts(" <ESC>");
    } else if (value >= 0x20 && value <= 0x7E) {
        app_puts(" '");
        app_putc(value);
        app_putc('\'');
    }
}

static void input_print_navigation(unsigned char value) {
    app_putc(' ');
    if (value == INPUT_ADAPTER_KEY_LEFT) {
        app_puts("LEFT");
    } else if (value == INPUT_ADAPTER_KEY_RIGHT) {
        app_puts("RIGHT");
    } else if (value == INPUT_ADAPTER_KEY_UP) {
        app_puts("UP");
    } else if (value == INPUT_ADAPTER_KEY_DOWN) {
        app_puts("DOWN");
    } else {
        app_puts("unknown");
    }
}

static void input_print_snes_buttons(unsigned int buttons) {
    unsigned char i;
    unsigned char any = 0;

    app_puts(" ");
    for (i = 0; i < sizeof(input_snes_buttons) / sizeof(input_snes_buttons[0]); i++) {
        if ((buttons & input_snes_buttons[i].mask) != 0) {
            if (any) {
                app_putc(',');
            }
            app_puts(input_snes_buttons[i].name);
            any = 1;
        }
    }

    if (!any) {
        app_puts("none");
    }
}

static void input_print_signed8(unsigned char value) {
    if ((value & 0x80) != 0) {
        app_putc('-');
        app_put_hex8((unsigned char)(0 - value));
    } else {
        app_putc('+');
        app_put_hex8(value);
    }
}

static void input_print_mouse_buttons(unsigned char buttons) {
    unsigned char any = 0;

    app_puts(" ");
    if ((buttons & 0x01) != 0) {
        app_puts("L");
        any = 1;
    }
    if ((buttons & 0x02) != 0) {
        if (any) {
            app_putc(',');
        }
        app_puts("R");
        any = 1;
    }
    if ((buttons & 0x04) != 0) {
        if (any) {
            app_putc(',');
        }
        app_puts("M");
        any = 1;
    }
    if (!any) {
        app_puts("none");
    }
}

static void input_print_message(input_adapter_message_t* message) {
    unsigned int value;

    app_puts("INPUT ");
    input_print_message_type(message->type);
    app_puts(" dev $");
    app_put_hex8(message->device);
    app_puts(" val $");
    app_put_hex8(message->value_hi);
    app_put_hex8(message->value_lo);
    if (message->type == INPUT_ADAPTER_MSG_KEY_CHAR) {
        input_print_char(message->value_lo);
    } else if (message->type == INPUT_ADAPTER_MSG_KEY_NAV) {
        input_print_navigation(message->value_lo);
    } else if (message->type == INPUT_ADAPTER_MSG_SNES_STATE) {
        value = ((unsigned int)message->value_hi << 8) | message->value_lo;
        input_print_snes_buttons(value);
    } else if (message->type == INPUT_ADAPTER_MSG_MOUSE_MOVE) {
        app_puts(" dx ");
        input_print_signed8(message->value_lo);
        app_puts(" dy ");
        input_print_signed8(message->value_hi);
    } else if (message->type == INPUT_ADAPTER_MSG_MOUSE_BTN) {
        input_print_mouse_buttons(message->value_lo);
    } else if (message->type == INPUT_ADAPTER_MSG_MOUSE_WHEEL) {
        app_puts(" dz ");
        input_print_signed8(message->value_lo);
    }
    app_putc('\n');
}

static void input_read_once(void) {
    input_adapter_message_t message;

    app_platform_adapter_host_read_message(&message);
    input_print_message(&message);
}

static void input_lines(void) {
    app_puts("INPUT ready ");
    app_putc(app_platform_adapter_host_ready() ? '1' : '0');
    app_puts(" data ");
    app_putc(app_platform_adapter_host_read_data_line() ? '1' : '0');
    app_putc('\n');
}

static void input_delay(void) {
    volatile unsigned int delay;

    for (delay = 0; delay < 0x4000; delay++) {
    }
}

static unsigned char input_matches_filter(input_adapter_message_t* message,
                                          unsigned char filter) {
    if (filter == INPUT_FILTER_CHARS) {
        return (unsigned char)(message->type == INPUT_ADAPTER_MSG_KEY_CHAR);
    }
    if (filter == INPUT_FILTER_SNES) {
        return (unsigned char)(message->type == INPUT_ADAPTER_MSG_SNES_STATE);
    }
    if (filter == INPUT_FILTER_MOUSE) {
        return (unsigned char)(message->type == INPUT_ADAPTER_MSG_MOUSE_MOVE ||
                               message->type == INPUT_ADAPTER_MSG_MOUSE_BTN ||
                               message->type == INPUT_ADAPTER_MSG_MOUSE_WHEEL);
    }
    return 1;
}

static void input_watch(unsigned char count, unsigned char filter) {
    unsigned char printed = 0;
    input_adapter_message_t message;

    app_puts("INPUT watch\n");
    while (printed < count) {
        if (app_input_poll(&message)) {
            if (app_control_event_is_abort(&message)) {
                input_print_message(&message);
                app_puts("INPUT: aborted\n");
                return;
            }
            if (input_matches_filter(&message, filter)) {
                input_print_message(&message);
                printed++;
            }
        } else {
            input_delay();
        }
    }
}

static void input_api_watch(unsigned char count) {
    unsigned char printed = 0;
    os_input_event_t message;

    app_puts("INPUT api\n");
    while (printed < count) {
        if (app_input_poll(&message)) {
            input_print_message(&message);
            if (app_control_event_is_abort(&message)) {
                app_puts("INPUT: aborted\n");
                return;
            }
            printed++;
        } else {
            input_delay();
        }
    }
}

static void input_abort_watch(void) {
    os_input_event_t event;

    app_puts("INPUT abort: press Ctrl-C on serial or adapter keyboard\n");
    for (;;) {
        if (app_input_poll(&event) && app_control_event_is_abort(&event)) {
            input_print_message(&event);
            app_puts("INPUT: aborted\n");
            return;
        }
    }
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    app_platform_adapter_host_init();

    if (argc == 2 && app_strcmp(argv[1], "abort") == 0) {
        input_abort_watch();
        return;
    }

    if (argc == 1) {
        input_read_once();
        return;
    }

    if (argc == 2 && app_strcmp(argv[1], "lines") == 0) {
        input_lines();
        return;
    }

    if ((argc == 2 || argc == 3) && app_strcmp(argv[1], "watch") == 0) {
        unsigned char count = 20;

        if (argc == 3 && !app_parse_number_u8_arg(argv[2], &count)) {
            app_puts("INPUT: count\n");
            return;
        }
        input_watch(count, INPUT_FILTER_ALL);
        return;
    }

    if ((argc == 2 || argc == 3) && app_strcmp(argv[1], "api") == 0) {
        unsigned char count = 20;

        if (argc == 3 && !app_parse_number_u8_arg(argv[2], &count)) {
            app_puts("INPUT: count\n");
            return;
        }
        input_api_watch(count);
        return;
    }

    if ((argc == 2 || argc == 3) && app_strcmp(argv[1], "chars") == 0) {
        unsigned char count = 20;

        if (argc == 3 && !app_parse_number_u8_arg(argv[2], &count)) {
            app_puts("INPUT: count\n");
            return;
        }
        input_watch(count, INPUT_FILTER_CHARS);
        return;
    }

    if ((argc == 2 || argc == 3) && app_strcmp(argv[1], "snes") == 0) {
        unsigned char count = 20;

        if (argc == 3 && !app_parse_number_u8_arg(argv[2], &count)) {
            app_puts("INPUT: count\n");
            return;
        }
        input_watch(count, INPUT_FILTER_SNES);
        return;
    }

    if ((argc == 2 || argc == 3) && app_strcmp(argv[1], "mouse") == 0) {
        unsigned char count = 20;

        if (argc == 3 && !app_parse_number_u8_arg(argv[2], &count)) {
            app_puts("INPUT: count\n");
            return;
        }
        input_watch(count, INPUT_FILTER_MOUSE);
        return;
    }

    app_puts("Usage: input [abort|lines|watch [count]|api [count]|chars [count]|snes [count]|mouse [count]]\n");
}
