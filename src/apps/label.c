#include "app_common.h"
#include "app_fat_write.h"
#include "app_status.h"

static char label[12];

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;

    if (argc > 2) {
        app_puts("Usage: label [name]\n");
        app_exit(1);
        return;
    }

    if (argc == 2) {
        status = app_fat_set_volume_label(argv[1]);
        if (status == FAT_OK) {
            app_exit_success();
            return;
        }
        app_print_fat_error("LABEL", argv[1], status);
        app_exit(1);
        return;
    }

    status = os->fat_get_volume_label(label, sizeof(label));
    if (status == FAT_OK) {
        app_puts("A: ");
        if (label[0]) {
            app_puts(label);
        } else {
            app_puts("<empty>");
        }
        app_putc('\n');
        app_exit_success();
        return;
    }

    if (status == FAT_ERR_NOTFOUND) {
        app_puts("A: <none>\n");
        app_exit_success();
        return;
    }

    app_print_fat_error("LABEL", "", status);
    app_exit(1);
}
