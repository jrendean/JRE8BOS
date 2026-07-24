#include "app_common.h"
#include "app_fat_write.h"
#include "app_status.h"

static unsigned char ren_is_current_drive(const char* path) {
    return (unsigned char)(path[1] != ':' ||
                           path[0] == 'A' || path[0] == 'a');
}

static const char* ren_last_separator(const char* path) {
    const char* last_sep = 0;

    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            last_sep = path;
        }
        path++;
    }

    return last_sep;
}

static const char* ren_strip_drive(const char* path) {
    if (path[0] != '\0' && path[1] == ':' &&
        (path[0] == 'A' || path[0] == 'a')) {
        return path + 2;
    }

    return path;
}

static unsigned char ren_same_parent(const char* old_path, const char* new_path) {
    const char* old_sep;
    const char* new_sep;

    old_path = ren_strip_drive(old_path);
    new_path = ren_strip_drive(new_path);
    old_sep = ren_last_separator(old_path);
    new_sep = ren_last_separator(new_path);
    if (old_sep == 0 || new_sep == 0) {
        return (unsigned char)(old_sep == new_sep);
    }

    while (old_path < old_sep && new_path < new_sep) {
        char old_c = *old_path;
        char new_c = *new_path;
        if (old_c >= 'a' && old_c <= 'z') {
            old_c = (char)(old_c - ('a' - 'A'));
        }
        if (new_c >= 'a' && new_c <= 'z') {
            new_c = (char)(new_c - ('a' - 'A'));
        }
        if (old_c != new_c) {
            return 0;
        }
        old_path++;
        new_path++;
    }

    return (unsigned char)(old_path == old_sep && new_path == new_sep);
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;
    const char* new_name;
    const char* new_sep;

    if (argc != 3 || app_has_wildcard(argv[1]) || app_has_wildcard(argv[2])) {
        app_puts("Usage: ren <old> <new>\n");
        app_exit(1);
        return;
    }
    if (!ren_is_current_drive(argv[1]) || !ren_is_current_drive(argv[2])) {
        app_puts("REN: bad drive\n");
        app_exit(1);
        return;
    }

    new_name = argv[2];
    new_sep = ren_last_separator(ren_strip_drive(argv[2]));
    if (new_sep != 0) {
        if (!ren_same_parent(argv[1], argv[2]) || new_sep[1] == '\0') {
            app_puts("REN: move unsupported\n");
            app_exit(1);
            return;
        }
        new_name = new_sep + 1;
    }

    status = app_fat_rename_file(argv[1], new_name);
    if (status != FAT_OK) {
        app_print_fat_error("REN", argv[1], status);
        app_exit(1);
        return;
    }

    app_exit_success();
}
