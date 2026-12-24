#include "app_common.h"
#include "app_fat_write.h"
#include "app_path.h"
#include "app_status.h"

static unsigned char del_delete_wildcard(const char* arg) {
    os_file_info_t info;
    fat_status_t status;
    unsigned char found;
    unsigned char deleted = 0;
    unsigned char failed = 0;
    char dirname[OS_PATH_MAX];
    char pattern[FAT_MAX_FILENAME];
    char path[OS_PATH_MAX];

    if (!app_path_split_dir_pattern(arg, dirname, sizeof(dirname), pattern, sizeof(pattern))) {
        app_puts("DEL: bad path\n");
        return 0;
    }

    status = app_dir_open(dirname);
    if (status != FAT_OK) {
        app_print_fat_error("DEL", dirname, status);
        return 0;
    }

    while (1) {
        status = app_dir_read(&info, &found);
        if (status != FAT_OK) {
            app_dir_close();
            app_print_fat_error("DEL", dirname, status);
            return 0;
        }
        if (!found) {
            break;
        }
        if (info.is_dir || !app_wildcard_match(pattern, info.filename)) {
            continue;
        }
        if (!app_path_join(path, sizeof(path), dirname, info.filename)) {
            app_print_fat_error("DEL", info.filename, FAT_ERR_FORMAT);
            failed = 1;
            continue;
        }

        status = app_fat_delete_file_zero(path);
        if (status != FAT_OK) {
            app_print_fat_error("DEL", path, status);
            failed = 1;
            continue;
        }
        deleted = 1;
    }

    app_dir_close();
    if (failed) {
        return 0;
    }
    if (!deleted) {
        app_print_fat_error("DEL", arg, FAT_ERR_NOTFOUND);
        return 0;
    }

    return 1;
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;

    if (argc != 2) {
        app_puts("Usage: del <filename>\n");
        app_exit(1);
        return;
    }
    if (!app_path_is_current_drive(argv[1])) {
        app_puts("DEL: bad drive\n");
        app_exit(1);
        return;
    }
    if (app_has_wildcard(argv[1])) {
        if (!del_delete_wildcard(argv[1])) {
            app_exit(1);
            return;
        }
        app_exit_success();
        return;
    }

    status = app_fat_delete_file_zero(argv[1]);
    if (status != FAT_OK) {
        app_print_fat_error("DEL", argv[1], status);
        app_exit(1);
        return;
    }

    app_exit_success();
}
