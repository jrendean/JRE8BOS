#include "app_common.h"
#include "app_status.h"

static void ls_print_size(unsigned long size) {
    app_put_dec32(size);
}

static void ls_print_entry(const os_file_info_t* info) {
    if (info->is_dir) {
        app_puts("<DIR>    ");
    } else {
        app_puts("FILE     ");
    }
    ls_print_size(info->file_size);
    app_putc(' ');
    app_puts(info->filename);
    app_putc('\n');
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    os_file_info_t info;
    fat_status_t status;
    unsigned char found;
    unsigned int printed = 0;
    const char* dirname = "";
    const char* display_dirname = "";

    if (argc > 2) {
        app_puts("Usage: ls [A:][DIR]\n");
        app_exit(1);
        return;
    }
    if (argc == 2) {
        dirname = argv[1];
        display_dirname = argv[1];
        if (display_dirname[0] != '\0' && display_dirname[1] == ':') {
            display_dirname += 2;
        }
    }

    status = app_dir_open(dirname);
    if (status != FAT_OK) {
        app_puts("LS: ");
        app_puts(app_fat_status_text(status));
        app_putc('\n');
        app_exit(1);
        return;
    }

    app_puts("A:");
    if (display_dirname[0] != '\0') {
        app_puts(display_dirname);
    }
    app_putc('\n');
    while (1) {
        status = app_dir_read(&info, &found);
        if (status != FAT_OK) {
            app_dir_close();
            app_puts("LS: ");
            app_puts(app_fat_status_text(status));
            app_putc('\n');
            app_exit(1);
            return;
        }
        if (!found) {
            break;
        }

        ls_print_entry(&info);
        printed++;
    }

    app_dir_close();
    app_put_dec16(printed);
    app_puts(" entries\n");
    app_exit_success();
}
