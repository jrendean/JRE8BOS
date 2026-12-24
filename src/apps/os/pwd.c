#include "app_common.h"

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    char cwd[OS_PATH_MAX];

    if (argc != 1) {
        app_puts("Usage: pwd\n");
        app_exit(1);
        return;
    }

    app_getcwd(cwd, sizeof(cwd));
    app_puts("A:\\");
    if (cwd[0] != '\0') {
        app_puts(cwd);
    }
    app_putc('\n');
    app_exit_success();
}
