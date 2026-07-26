#include "app_common.h"
#include "app_fat_write.h"
#include "app_status.h"

static unsigned char copy_is_current_drive(const char* path) {
    return (unsigned char)(path[1] != ':' ||
                           path[0] == 'A' || path[0] == 'a');
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;

    if (argc != 3) {
        app_puts("Usage: copy <src> <dst>\n");
        app_exit(1);
        return;
    }

    if (!copy_is_current_drive(argv[1]) || !copy_is_current_drive(argv[2])) {
        app_puts("COPY: bad drive\n");
        app_exit(1);
        return;
    }

    status = app_fat_copy_file_new(argv[1], argv[2]);
    if (status != FAT_OK) {
        app_print_fat_error("COPY", status == FAT_ERR_NOTFOUND ? argv[1] : argv[2], status);
        app_exit(1);
        return;
    }

    app_exit_success();
}
