#include "app_common.h"
#include "app_path.h"
#include "app_fat_write.h"
#include "app_status.h"

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;

    if (argc != 2 || app_has_wildcard(argv[1])) {
        app_puts("Usage: rmdir <dirname>\n");
        app_exit(1);
        return;
    }
    if (!app_path_is_current_drive(argv[1])) {
        app_puts("RMDIR: bad drive\n");
        app_exit(1);
        return;
    }

    status = app_fat_rmdir(argv[1]);
    if (status != FAT_OK) {
        app_print_fat_error("RMDIR", argv[1], status);
        app_exit(1);
        return;
    }

    app_exit_success();
}
