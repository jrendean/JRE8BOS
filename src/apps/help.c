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

    app_puts("console out s|v|b\n");
    app_puts("cd [dir]\n");
    app_puts("status\n");
    app_puts("debug run <addr>\n");
    app_puts("external: help pwd led lcd vera debug sd bank cat load label ls hexdump touch del ren echo mkdir rmdir copy\n");
    app_puts("aliases: dir=ls type=cat\n");
    app_exit_success();
}
