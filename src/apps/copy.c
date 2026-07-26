#include "app_common.h"
#include "app_fat_write.h"
#include "app_path.h"
#include "app_status.h"

static const char* copy_dest_dir_arg(const char* path) {
    path = app_path_strip_current_drive(path);
    if ((path[0] == '.' && path[1] == '\0') ||
        path[0] == '\0') {
        return "";
    }

    return path;
}

static unsigned char copy_wildcard(const char* src_arg, const char* dst_arg) {
    os_file_info_t info;
    fat_status_t status;
    unsigned char found;
    unsigned char copied = 0;
    unsigned char failed = 0;
    char src_dir[OS_PATH_MAX];
    char pattern[FAT_MAX_FILENAME];
    char src_path[OS_PATH_MAX];
    char dst_path[OS_PATH_MAX];
    const char* dst_dir = copy_dest_dir_arg(dst_arg);

    if (app_has_wildcard(dst_arg)) {
        app_puts("COPY: bad path\n");
        return 0;
    }
    if (!app_path_split_dir_pattern(src_arg, src_dir, sizeof(src_dir), pattern, sizeof(pattern))) {
        app_puts("COPY: bad path\n");
        return 0;
    }

    status = app_dir_open(dst_dir);
    if (status != FAT_OK) {
        app_print_fat_error("COPY", dst_arg, status);
        return 0;
    }
    app_dir_close();

    status = app_dir_open(src_dir);
    if (status != FAT_OK) {
        app_print_fat_error("COPY", src_arg, status);
        return 0;
    }

    while (1) {
        status = app_dir_read(&info, &found);
        if (status != FAT_OK) {
            app_dir_close();
            app_print_fat_error("COPY", src_arg, status);
            return 0;
        }
        if (!found) {
            break;
        }
        if (info.is_dir || !app_wildcard_match(pattern, info.filename)) {
            continue;
        }
        if (!app_path_join(src_path, sizeof(src_path), src_dir, info.filename) ||
            !app_path_join(dst_path, sizeof(dst_path), dst_dir, info.filename)) {
            app_print_fat_error("COPY", info.filename, FAT_ERR_FORMAT);
            failed = 1;
            continue;
        }

        status = app_fat_copy_file_new(src_path, dst_path);
        if (status != FAT_OK) {
            app_print_fat_error("COPY", status == FAT_ERR_NOTFOUND ? src_path : dst_path, status);
            failed = 1;
            continue;
        }
        copied = 1;
    }

    app_dir_close();
    if (failed) {
        return 0;
    }
    if (!copied) {
        app_print_fat_error("COPY", src_arg, FAT_ERR_NOTFOUND);
        return 0;
    }

    return 1;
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

    if (!app_path_is_current_drive(argv[1]) || !app_path_is_current_drive(argv[2])) {
        app_puts("COPY: bad drive\n");
        app_exit(1);
        return;
    }
    if (app_has_wildcard(argv[1]) || app_has_wildcard(argv[2])) {
        if (!copy_wildcard(argv[1], argv[2])) {
            app_exit(1);
            return;
        }
        app_exit_success();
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
