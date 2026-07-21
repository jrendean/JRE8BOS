#include "app_common.h"
#include "app_status.h"

static char label[12];

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;

    if (argc != 1) {
        app_puts("Usage: label\n");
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

    app_puts("LABEL: ");
    app_puts(app_fat_status_text(status));
    app_putc('\n');
    app_exit(1);
}
