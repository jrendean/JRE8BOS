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
    app_puts("date [/t|mm-dd-yyyy]\n");
    app_puts("date /time [hh:mm[:ss]]\n");
    app_puts("date /sqw [hz|off]\n");
    app_puts("date /status\n");
    app_puts("i2c [/mfp high|low]\n");
    app_puts("path: current; os; diag; utils\n");
    app_puts("shell: type a prefix then Up/Down for history; Tab completes names\n");
    app_puts("aliases: ls=dir cat=type\n");
    app_puts("wheel: ECHO INVERT > A:/OS/WHEEL.CFG\n");
    app_puts("       ECHO NORMAL > A:/OS/WHEEL.CFG\n");
    app_puts("sdrecv <8.3 path> [/Y] (PC upload)\n");
    app_exit_success();
}
