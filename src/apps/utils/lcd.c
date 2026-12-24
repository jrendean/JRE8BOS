#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "platform.h"

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    int i;
    unsigned char x;
    unsigned char y;
    char* comma;

    if (argc < 2) {
        app_puts("Usage: lcd <clear|echo|goto> ...\n");
        app_puts("  lcd clear\n");
        app_puts("  lcd echo <text...>\n");
        app_puts("  lcd goto x,y\n");
        return;
    }

    if (app_strcmp(argv[1], "clear") == 0) {
        if (argc != 2) {
            app_puts("Usage: lcd clear\n");
            return;
        }
        lcd_init();
        lcd_clear();
        return;
    }

    if (app_strcmp(argv[1], "echo") == 0) {
        if (argc < 3) {
            app_puts("Usage: lcd echo <text...>\n");
            return;
        }

        lcd_init();
        for (i = 2; i < argc; i++) {
            if (i > 2) {
                lcd_putc(' ');
            }
            lcd_printstring(argv[i]);
        }
        return;
    }

    if (app_strcmp(argv[1], "goto") == 0) {
        if (argc != 3) {
            app_puts("Usage: lcd goto x,y\n");
            return;
        }

        comma = app_strchr(argv[2], ',');
        if (comma == 0) {
            app_puts("ERR: expected x,y\n");
            return;
        }

        *comma = '\0';
        if (!app_parse_dec_u8_arg(argv[2], &x) || !app_parse_dec_u8_arg(comma + 1, &y)) {
            app_puts("ERR: x and y must be 0..255\n");
            return;
        }

        lcd_init();
        lcd_goto(x, y);
        return;
    }

    app_puts("ERR: unknown lcd command\n");
}
