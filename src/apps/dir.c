#include "app_common.h"
#include "app_status.h"

#define DIR_COLUMNS 3

static void dir_print_name(const char* filename) {
    unsigned int i = 0;
    unsigned int name_chars = 0;
    unsigned int ext_chars = 0;
    unsigned char in_ext = 0;
    char c;

    while (name_chars < 8) {
        c = filename[i];
        if (c == '\0' || c == '.') {
            break;
        }
        app_putc(c);
        i++;
        name_chars++;
    }

    while (name_chars < 8) {
        app_putc(' ');
        name_chars++;
    }

    if (filename[i] == '.') {
        i++;
        in_ext = 1;
    }

    while (ext_chars < 3) {
        c = in_ext ? filename[i] : '\0';
        if (c == '\0') {
            app_putc(' ');
        } else {
            app_putc(c);
            i++;
        }
        ext_chars++;
    }
}

static void dir_print_attrs(unsigned char attributes) {
    app_putc((attributes & FAT_ATTR_READ_ONLY) ? 'R' : '-');
    app_putc((attributes & FAT_ATTR_HIDDEN) ? 'H' : '-');
    app_putc((attributes & FAT_ATTR_SYSTEM) ? 'S' : '-');
    app_putc((attributes & FAT_ATTR_DIRECTORY) ? 'D' : '-');
    app_putc((attributes & FAT_ATTR_ARCHIVE) ? 'A' : '-');
}

static unsigned char dir_is_current_drive(const char* path) {
    return (unsigned char)(path[1] != ':' ||
                           path[0] == 'A' || path[0] == 'a');
}

static const char* dir_strip_current_drive(const char* path) {
    if (path[0] != '\0' && path[1] == ':' &&
        (path[0] == 'A' || path[0] == 'a')) {
        return path + 2;
    }

    return path;
}

static unsigned char dir_path_has_separator(const char* path) {
    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            return 1;
        }
        path++;
    }

    return 0;
}

static unsigned char dir_split_pattern(const char* arg,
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
    if (!dir_is_current_drive(arg)) {
        return 0;
    }

    path = dir_strip_current_drive(arg);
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

    while (path < last_sep) {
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
    fat_status_t status;
    unsigned int printed = 0;
    unsigned char found;
    os_file_info_t info;
    char dirname[OS_PATH_MAX];
    char pattern[FAT_MAX_FILENAME];
    const char* arg = "";

    if (argc > 2) {
        app_puts("Usage: dir [A:][DIR|PATTERN]\n");
        app_exit(1);
        return;
    }
    if (argc == 2) {
        arg = argv[1];
    }
    if (!dir_split_pattern(arg, dirname, sizeof(dirname), pattern, sizeof(pattern))) {
        app_puts("DIR: bad path\n");
        app_exit(1);
        return;
    }

    status = app_dir_open(dirname);
    if (status == FAT_ERR_NOTFOUND && argc == 2) {
        const char* path = dir_strip_current_drive(arg);
        if (!app_has_wildcard(path) && !dir_path_has_separator(path)) {
            if (app_strlen(path) < sizeof(pattern)) {
                app_strcopy(pattern, path, sizeof(pattern));
                dirname[0] = '\0';
                status = app_dir_open(dirname);
            }
        }
    }
    if (status != FAT_OK) {
        app_print_fat_error("DIR", dirname, status);
        app_exit(1);
        return;
    }

    app_puts("A: ");
    while (1) {
        status = app_dir_read(&info, &found);
        if (status != FAT_OK) {
            app_putc('\n');
            app_dir_close();
            app_print_fat_error("DIR", dirname, status);
            app_exit(1);
            return;
        }
        if (!found) {
            break;
        }
        if (!app_wildcard_match(pattern, info.filename)) {
            continue;
        }

        dir_print_name(info.filename);
        app_putc(' ');
        dir_print_attrs(info.attributes);
        printed++;
        if ((printed % DIR_COLUMNS) == 0) {
            app_puts("\nA: ");
        } else {
            app_puts(" : ");
        }
    }

    if (printed == 0 || (printed % DIR_COLUMNS) != 0) {
        app_putc('\n');
    }
    app_dir_close();
    app_exit_success();
}
