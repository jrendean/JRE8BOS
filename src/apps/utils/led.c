#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "platform.h"

static int parse_led_arg(const char* s, unsigned char* led) {
    if (s[0] < '1' || s[0] > '9' || s[1] != '\0') {
        return 0;
    }

    *led = (unsigned char)(s[0] - '0');
    return 1;
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    unsigned char count;
    unsigned char led;
    unsigned char on;

    if (argc != 3) {
        app_puts("Usage: led <all|n> <on|off>\n");
        return;
    }

    if (app_strcmp(argv[2], "on") == 0) {
        on = 1;
    } else if (app_strcmp(argv[2], "off") == 0) {
        on = 0;
    } else {
        app_puts("ERR: expected on or off\n");
        return;
    }

    platform_led_init();
    count = platform_led_count();

    if (app_strcmp(argv[1], "all") == 0) {
        for (led = 1; led <= count; led++) {
            platform_led_set(led, on);
        }
        return;
    }

    if (!parse_led_arg(argv[1], &led) || led > count) {
        app_puts("ERR: bad LED number\n");
        return;
    }

    platform_led_set(led, on);
}
