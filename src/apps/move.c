#include "app_common.h"
#include "app_fat_write.h"
#include "app_status.h"

static unsigned char move_is_current_drive(const char* path) {
    return (unsigned char)(path[1] != ':' ||
                           path[0] == 'A' || path[0] == 'a');
}

static const char* move_last_separator(const char* path) {
    const char* last_sep = 0;

    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            last_sep = path;
        }
        path++;
    }

    return last_sep;
}

static const char* move_strip_drive(const char* path) {
    if (path[0] != '\0' && path[1] == ':' &&
        (path[0] == 'A' || path[0] == 'a')) {
        return path + 2;
    }

    return path;
}

static char move_upper_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }

    return c;
}

static unsigned char move_same_parent(const char* old_path, const char* new_path) {
    const char* old_sep;
    const char* new_sep;

    old_path = move_strip_drive(old_path);
    new_path = move_strip_drive(new_path);
    old_sep = move_last_separator(old_path);
    new_sep = move_last_separator(new_path);
    if (old_sep == 0 || new_sep == 0) {
        return (unsigned char)(old_sep == new_sep);
    }

    while (old_path < old_sep && new_path < new_sep) {
        if (move_upper_char(*old_path) != move_upper_char(*new_path)) {
            return 0;
        }
        old_path++;
        new_path++;
    }

    return (unsigned char)(old_path == old_sep && new_path == new_sep);
}

static const char* move_basename(const char* path) {
    const char* sep = move_last_separator(move_strip_drive(path));

    if (sep == 0) {
        return move_strip_drive(path);
    }

    return sep + 1;
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;

    if (argc != 3 || app_has_wildcard(argv[1]) || app_has_wildcard(argv[2])) {
        app_puts("Usage: move <old> <new>\n");
        app_exit(1);
        return;
    }
    if (!move_is_current_drive(argv[1]) || !move_is_current_drive(argv[2])) {
        app_puts("MOVE: bad drive\n");
        app_exit(1);
        return;
    }
    if (move_basename(argv[2])[0] == '\0') {
        app_puts("MOVE: bad path\n");
        app_exit(1);
        return;
    }

    if (move_same_parent(argv[1], argv[2])) {
        status = app_fat_rename_file(argv[1], move_basename(argv[2]));
        if (status != FAT_OK) {
            app_print_fat_error("MOVE", argv[1], status);
            app_exit(1);
            return;
        }
        app_exit_success();
        return;
    }

    status = app_fat_copy_file_new(argv[1], argv[2]);
    if (status != FAT_OK) {
        app_print_fat_error("MOVE", status == FAT_ERR_NOTFOUND ? argv[1] : argv[2], status);
        app_exit(1);
        return;
    }

    status = app_fat_delete_file_zero(argv[1]);
    if (status != FAT_OK) {
        app_print_fat_error("MOVE", argv[1], status);
        app_exit(1);
        return;
    }

    app_exit_success();
}
