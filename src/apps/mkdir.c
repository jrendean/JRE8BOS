#include "app_common.h"
#include "app_fat_write.h"
#include "app_status.h"

static unsigned char mkdir_is_current_drive(const char* path) {
    return (unsigned char)(path[1] != ':' ||
                           path[0] == 'A' || path[0] == 'a');
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;

    if (argc != 2 || app_has_wildcard(argv[1])) {
        app_puts("Usage: mkdir <dirname>\n");
        app_exit(1);
        return;
    }
    if (!mkdir_is_current_drive(argv[1])) {
        app_puts("MKDIR: bad drive\n");
        app_exit(1);
        return;
    }

    status = app_fat_mkdir(argv[1]);
    if (status != FAT_OK) {
        app_print_fat_error("MKDIR", argv[1], status);
        app_exit(1);
        return;
    }

    app_exit_success();
}
