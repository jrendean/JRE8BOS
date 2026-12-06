/* Shared COPY/MOVE frontend, specialized at compile time to preserve each
 * small command's linked footprint and transaction/cancellation ordering.
 * Included once by its command adapter; no extra resident service or state. */
#include "app_common.h"
#include "app_fat_write.h"
#include "app_path.h"
#include "app_status.h"
#include "app_control.h"

/* Poll only outside a complete file/overwrite/move operation. */
static unsigned char transfer_check_abort(void) {
    if (app_control_aborted()) return 1;
    if (!app_control_poll_abort()) return 0;
    app_puts(APP_TRANSFER_NAME ": aborted\n");
    return 1;
}

static const char* transfer_dest_dir_arg(const char* path) {
    path = app_path_strip_current_drive(path);
    if ((path[0] == '.' && path[1] == '\0') ||
        path[0] == '\0') {
        return "";
    }

    return path;
}

static unsigned char transfer_is_y_arg(const char* arg) {
    if (arg[0] != '/') {
        return 0;
    }
    if (arg[1] != 'y' && arg[1] != 'Y') {
        return 0;
    }

    return (unsigned char)(arg[2] == '\0');
}

static char transfer_upper_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }

    return c;
}

static unsigned char transfer_same_arg(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (transfer_upper_char(*a) != transfer_upper_char(*b)) {
            return 0;
        }
        a++;
        b++;
    }

    return (unsigned char)(*a == '\0' && *b == '\0');
}

static unsigned char transfer_delete_dest_for_overwrite(const char* path) {
    fat_status_t status = app_fat_delete_file_zero(path);
    if (status == FAT_OK || status == FAT_ERR_NOTFOUND) {
        return 1;
    }

    app_print_fat_error(APP_TRANSFER_NAME, path, status);
    return 0;
}

static const char* transfer_source_leaf(const char* path) {
    const char* leaf;

    path = app_path_strip_current_drive(path);
    leaf = path;
    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            leaf = path + 1;
        }
        path++;
    }
    return leaf;
}

static unsigned char transfer_resolve_dest_file(const char* src_path,
                                            const char* dst_arg,
                                            char* dst_path,
                                            unsigned int dst_path_max) {
    fat_status_t status;
    const char* leaf;
    char dst_dir[OS_PATH_MAX];

    status = app_dir_open(dst_arg);
    if (status != FAT_OK) {
        app_strcopy(dst_path, dst_arg, dst_path_max);
        return 1;
    }
    app_dir_close();

    leaf = transfer_source_leaf(src_path);
    if (leaf[0] == '\0' || app_has_wildcard(leaf)) {
        return 0;
    }
    if (!app_path_normalize(transfer_dest_dir_arg(dst_arg), dst_dir, sizeof(dst_dir))) {
        return 0;
    }
    return app_path_join(dst_path, dst_path_max, dst_dir, leaf);
}

static unsigned char transfer_file_to_path(const char* src_path,
                                        const char* dst_path,
                                        unsigned char overwrite) {
    fat_status_t status;

    status = app_fat_copy_file_new(src_path, dst_path);
    if (status == FAT_ERR_EXISTS && overwrite) {
        if (transfer_same_arg(src_path, dst_path)) {
            app_print_fat_error(APP_TRANSFER_NAME, dst_path, FAT_ERR_EXISTS);
            return 0;
        }
        if (!transfer_delete_dest_for_overwrite(dst_path)) {
            return 0;
        }
        status = app_fat_copy_file_new(src_path, dst_path);
    }
    if (status != FAT_OK) {
        app_print_fat_error(APP_TRANSFER_NAME, status == FAT_ERR_NOTFOUND ? src_path : dst_path, status);
        return 0;
    }

#if defined(APP_TRANSFER_MOVE)
    /* The destination is committed before source deletion. Never poll here. */
    status = app_fat_delete_file_zero(src_path);
    if (status != FAT_OK) {
        app_print_fat_error(APP_TRANSFER_NAME, src_path, status);
        return 0;
    }
#endif
    return 1;
}

/* A wildcard batch already has a destination filename. Re-probing it through
 * dir_open would invalidate the resident source directory iterator. */
static unsigned char transfer_one_file(const char* src_path,
                                   const char* dst_path,
                                   unsigned char overwrite) {
    char resolved_dst_path[OS_PATH_MAX];
    if (!transfer_resolve_dest_file(src_path, dst_path, resolved_dst_path, sizeof(resolved_dst_path))) {
        app_print_fat_error(APP_TRANSFER_NAME, dst_path, FAT_ERR_FORMAT);
        return 0;
    }
    return transfer_file_to_path(src_path, resolved_dst_path, overwrite);
}

static unsigned char transfer_wildcard(const char* src_arg,
                                   const char* dst_arg,
                                   unsigned char overwrite) {
    os_file_info_t info;
    fat_status_t status;
    unsigned char found;
    unsigned char copied = 0;
    unsigned char failed = 0;
    char src_dir[OS_PATH_MAX];
    char pattern[FAT_MAX_FILENAME];
    char src_path[OS_PATH_MAX];
    char dst_path[OS_PATH_MAX];
    char dst_dir[OS_PATH_MAX];

    if (app_has_wildcard(dst_arg)) {
        app_puts(APP_TRANSFER_NAME ": bad path\n");
        return 0;
    }
    if (!app_path_normalize(transfer_dest_dir_arg(dst_arg), dst_dir, sizeof(dst_dir))) {
        app_puts(APP_TRANSFER_NAME ": bad path\n");
        return 0;
    }
    if (!app_path_split_dir_pattern(src_arg, src_dir, sizeof(src_dir), pattern, sizeof(pattern))) {
        app_puts(APP_TRANSFER_NAME ": bad path\n");
        return 0;
    }

    status = app_dir_open(dst_dir);
    if (status != FAT_OK) {
        app_print_fat_error(APP_TRANSFER_NAME, dst_arg, status);
        return 0;
    }
    app_dir_close();

    status = app_dir_open(src_dir);
    if (status != FAT_OK) {
        app_print_fat_error(APP_TRANSFER_NAME, src_arg, status);
        return 0;
    }

    while (1) {
        if (transfer_check_abort()) break;
        status = app_dir_read(&info, &found);
        if (status != FAT_OK) {
            app_dir_close();
            app_print_fat_error(APP_TRANSFER_NAME, src_arg, status);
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
            app_print_fat_error(APP_TRANSFER_NAME, info.filename, FAT_ERR_FORMAT);
            failed = 1;
            continue;
        }

        if (transfer_check_abort()) break;
        if (!transfer_file_to_path(src_path, dst_path, overwrite)) {
            failed = 1;
            continue;
        }
        copied = 1;
    }

    app_dir_close();
    if (app_control_aborted()) return 0;
    if (failed) {
        return 0;
    }
    if (!copied) {
        app_print_fat_error(APP_TRANSFER_NAME, src_arg, FAT_ERR_NOTFOUND);
        return 0;
    }

    return 1;
}

void transient_main(void) {
    char* argv[4];
    int argc = app_get_args(transient_command_line, argv, 4);
    const char* src_arg;
    const char* dst_arg;
    unsigned char overwrite = 0;
    unsigned char success;

    if (argc == 3) {
        src_arg = argv[1];
        dst_arg = argv[2];
    } else if (argc == 4 && transfer_is_y_arg(argv[1])) {
        overwrite = 1;
        src_arg = argv[2];
        dst_arg = argv[3];
    } else if (argc == 4 && transfer_is_y_arg(argv[3])) {
        overwrite = 1;
        src_arg = argv[1];
        dst_arg = argv[2];
    } else {
        app_puts(APP_TRANSFER_USAGE);
        app_exit(1);
        return;
    }

    if (!app_path_is_current_drive(src_arg) || !app_path_is_current_drive(dst_arg)) {
        app_puts(APP_TRANSFER_NAME ": bad drive\n");
        app_exit(1);
        return;
    }
    if (transfer_check_abort()) {
        app_exit(1);
        return;
    }
    if (app_has_wildcard(src_arg) || app_has_wildcard(dst_arg)) {
        success = transfer_wildcard(src_arg, dst_arg, overwrite);
    } else {
        success = transfer_one_file(src_arg, dst_arg, overwrite);
    }
    /* A queued Ctrl-C waits for the current file's overwrite/cleanup and, for
     * MOVE, source deletion. Completed files remain committed. */
    if (transfer_check_abort()) success = 0;
    app_exit(success ? 0 : 1);
}
