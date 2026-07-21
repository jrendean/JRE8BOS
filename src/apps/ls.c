#include "app_common.h"
#include "app_status.h"

static void ls_print_size(unsigned long size) {
    app_put_dec32(size);
}

static void ls_print_attrs(unsigned char attributes) {
    app_putc((attributes & FAT_ATTR_READ_ONLY) ? 'R' : '-');
    app_putc((attributes & FAT_ATTR_HIDDEN) ? 'H' : '-');
    app_putc((attributes & FAT_ATTR_SYSTEM) ? 'S' : '-');
    app_putc((attributes & FAT_ATTR_DIRECTORY) ? 'D' : '-');
    app_putc((attributes & FAT_ATTR_ARCHIVE) ? 'A' : '-');
}

static void ls_print_entry(const os_file_info_t* info) {
    if (info->is_dir) {
        app_puts("<DIR> ");
    } else {
        app_puts("FILE  ");
    }
    ls_print_attrs(info->attributes);
    app_putc(' ');
    ls_print_size(info->file_size);
    app_putc(' ');
    app_puts(info->filename);
    app_putc('\n');
}

static unsigned char ls_is_current_drive(const char* path) {
    return (unsigned char)(path[1] != ':' ||
                           path[0] == 'A' || path[0] == 'a');
}

static const char* ls_strip_current_drive(const char* path) {
    if (path[0] != '\0' && path[1] == ':' &&
        (path[0] == 'A' || path[0] == 'a')) {
        return path + 2;
    }

    return path;
}

static unsigned char ls_split_dir_pattern(const char* arg,
                                          char* dirname,
                                          unsigned int dirname_max,
                                          char* pattern,
                                          unsigned int pattern_max) {
    const char* path;
    const char* scan;
    const char* last_sep = 0;
    unsigned int len = 0;

    if (dirname_max == 0 || pattern_max == 0) {
        return 0;
    }

    dirname[0] = '\0';
    app_strcopy(pattern, "*", pattern_max);
    if (arg == 0 || arg[0] == '\0') {
        return 1;
    }
    if (!ls_is_current_drive(arg)) {
        return 0;
    }

    path = ls_strip_current_drive(arg);
    scan = path;
    while (*scan != '\0') {
        if (*scan == '/' || *scan == '\\') {
            last_sep = scan;
        }
        scan++;
    }

    if (last_sep == 0) {
        if (!app_has_wildcard(path)) {
            if (app_strlen(path) >= dirname_max) {
                return 0;
            }
            app_strcopy(dirname, path, dirname_max);
            return 1;
        }
        if (app_strlen(path) >= pattern_max) {
            return 0;
        }
        app_strcopy(pattern, path, pattern_max);
        return 1;
    }

    if (last_sep == path) {
        if (dirname_max < 2) {
            return 0;
        }
        dirname[0] = *last_sep;
        dirname[1] = '\0';
    } else while (path < last_sep) {
        if (len >= dirname_max - 1) {
            dirname[0] = '\0';
            return 0;
        }
        dirname[len++] = *path++;
        dirname[len] = '\0';
    }
    if (app_strlen(last_sep + 1) >= pattern_max) {
        return 0;
    }
    app_strcopy(pattern, last_sep + 1, pattern_max);

    return (unsigned char)(pattern[0] != '\0');
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    os_file_info_t info;
    fat_status_t status;
    unsigned char found;
    unsigned int printed = 0;
    char dirname[OS_PATH_MAX];
    char pattern[FAT_MAX_FILENAME];
    const char* arg = "";

    if (argc > 2) {
        app_puts("Usage: ls [A:][DIR|PATTERN]\n");
        app_exit(1);
        return;
    }
    if (argc == 2) {
        arg = argv[1];
    }
    if (!ls_split_dir_pattern(arg, dirname, sizeof(dirname), pattern, sizeof(pattern))) {
        app_puts("LS: bad path\n");
        app_exit(1);
        return;
    }

    status = app_dir_open(dirname);
    if (status == FAT_ERR_NOTFOUND && argc == 2) {
        const char* path = ls_strip_current_drive(arg);
        if (!app_has_wildcard(path)) {
            if (path[0] != '\0' && app_strchr((char*)path, '/') == 0 && app_strchr((char*)path, '\\') == 0 &&
                app_strlen(path) < sizeof(pattern)) {
                app_strcopy(pattern, path, sizeof(pattern));
                dirname[0] = '\0';
                status = app_dir_open(dirname);
            }
        }
    }
    if (status != FAT_OK) {
        app_print_fat_error("LS", dirname, status);
        app_exit(1);
        return;
    }

    app_puts("A:");
    if (dirname[0] != '\0') {
        app_puts(dirname);
    }
    app_putc('\n');
    while (1) {
        status = app_dir_read(&info, &found);
        if (status != FAT_OK) {
            app_dir_close();
            app_print_fat_error("LS", dirname, status);
            app_exit(1);
            return;
        }
        if (!found) {
            break;
        }
        if (!app_wildcard_match(pattern, info.filename)) {
            continue;
        }

        ls_print_entry(&info);
        printed++;
    }

    app_dir_close();
    app_put_dec16(printed);
    app_puts(" entries\n");
    app_exit_success();
}
