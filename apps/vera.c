#include "app_common.h"

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    int i;
    const char* p;
    unsigned char x;
    unsigned char y;
    char* comma;

    if (argc < 2) {
        app_puts("Usage: vera <clear|echo|goto> ...\n");
        app_puts("  vera clear\n");
        app_puts("  vera echo <text...>  (supports \\n, \\r, \\t, \\\\)\n");
        app_puts("  vera goto x,y\n");
        return;
    }

    if (app_strcmp(argv[1], "clear") == 0) {
        if (argc != 2) {
            app_puts("Usage: vera clear\n");
            return;
        }
        bios_vera_clear();
        return;
    }

    if (app_strcmp(argv[1], "echo") == 0) {
        if (argc < 3) {
            app_puts("Usage: vera echo <text...>  (supports \\n, \\r, \\t, \\\\)\n");
            return;
        }

        for (i = 2; i < argc; i++) {
            if (i > 2) {
                bios_vera_putc(' ');
            }

            p = argv[i];
            while (*p != '\0') {
                if (*p == '\\') {
                    p++;
                    if (*p == '\0') {
                        bios_vera_putc('\\');
                        break;
                    }

                    if (*p == 'n') {
                        bios_vera_putc('\n');
                    } else if (*p == 'r') {
                        bios_vera_putc('\r');
                    } else if (*p == 't') {
                        bios_vera_putc('\t');
                    } else {
                        bios_vera_putc('\\');
                        bios_vera_putc(*p);
                    }
                } else {
                    bios_vera_putc(*p);
                }

                p++;
            }
        }
        bios_vera_putc('\n');
        return;
    }

    if (app_strcmp(argv[1], "goto") == 0) {
        if (argc != 3) {
            app_puts("Usage: vera goto x,y\n");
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

        bios_vera_goto(x, y);
        return;
    }

    app_puts("ERR: unknown vera command\n");
}
