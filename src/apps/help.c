#include "app_common.h"

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    if (argc != 1) {
        app_puts("Usage: help\n");
        app_exit(1);
        return;
    }

    app_puts("cd [dir]\n");
    app_puts("media refresh\n");
    app_puts("status\n");
    app_puts("utilities: util\\bank util\\input\n");
    app_puts("aliases: ls=dir cat=type\n");
    app_exit_success();
}
