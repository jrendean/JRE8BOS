#include "app_common.h"
#include "app_fat_write.h"
#include "app_path.h"
#include "app_status.h"

static unsigned char attrib_flag(char c) {
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - ('a' - 'A'));
    }
    switch (c) {
        case 'R': return FAT_ATTR_READ_ONLY;
        case 'H': return FAT_ATTR_HIDDEN;
        case 'S': return FAT_ATTR_SYSTEM;
        case 'A': return FAT_ATTR_ARCHIVE;
    }
    return 0;
}

static void attrib_print(unsigned char attributes) {
    app_putc((attributes & FAT_ATTR_READ_ONLY) ? 'R' : '-');
    app_putc((attributes & FAT_ATTR_HIDDEN) ? 'H' : '-');
    app_putc((attributes & FAT_ATTR_SYSTEM) ? 'S' : '-');
    app_putc((attributes & FAT_ATTR_DIRECTORY) ? 'D' : '-');
    app_putc((attributes & FAT_ATTR_ARCHIVE) ? 'A' : '-');
}

static fat_status_t attrib_find_info(const char* path, os_file_info_t* info) {
    char dirname[OS_PATH_MAX];
    char normalized[OS_PATH_MAX];
    char pattern[FAT_MAX_FILENAME];
    const char* scan;
    const char* last_sep = 0;
    unsigned int len = 0;
    fat_status_t status;
    unsigned char found;

    if (!app_path_normalize(path, normalized, sizeof(normalized))) {
        return FAT_ERR_NOTFOUND;
    }
    scan = normalized;
    while (*scan != '\0') {
        if (*scan == '/' || *scan == '\\') {
            last_sep = scan;
        }
        scan++;
    }

    if (last_sep == 0) {
        dirname[0] = '\0';
        app_strcopy(pattern, normalized, sizeof(pattern));
    } else {
        scan = normalized;
        while (scan < last_sep) {
            if (len >= sizeof(dirname) - 1) {
                return FAT_ERR_NOTFOUND;
            }
            dirname[len++] = *scan++;
        }
        dirname[len] = '\0';
        app_strcopy(pattern, last_sep + 1, sizeof(pattern));
    }

    if (pattern[0] == '\0' || app_has_wildcard(pattern)) {
        return FAT_ERR_NOTFOUND;
    }

    status = app_dir_open(dirname);
    if (status != FAT_OK) {
        return status;
    }
    while (1) {
        status = app_dir_read(info, &found);
        if (status != FAT_OK) {
            app_dir_close();
            return status;
        }
        if (!found) {
            app_dir_close();
            return FAT_ERR_NOTFOUND;
        }
        if (app_wildcard_match(pattern, info->filename)) {
            app_dir_close();
            return FAT_OK;
        }
    }
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    unsigned char set_mask = 0;
    unsigned char clear_mask = 0;
    const char* path;
    int i;
    unsigned char flag;
    os_file_info_t info;
    fat_status_t status;

    if (argc < 2) {
        app_puts("Usage: attrib [+r|-r] [+h|-h] [+s|-s] [+a|-a] <file>\n");
        app_exit(1);
        return;
    }

    path = argv[argc - 1];
    for (i = 1; i < argc - 1; i++) {
        if ((argv[i][0] != '+' && argv[i][0] != '-') || argv[i][2] != '\0') {
            app_puts("ATTRIB: bad flag\n");
            app_exit(1);
            return;
        }
        flag = attrib_flag(argv[i][1]);
        if (flag == 0) {
            app_puts("ATTRIB: bad flag\n");
            app_exit(1);
            return;
        }
        if (argv[i][0] == '+') {
            set_mask |= flag;
            clear_mask &= (unsigned char)~flag;
        } else {
            clear_mask |= flag;
            set_mask &= (unsigned char)~flag;
        }
    }

    if (argc == 2) {
        status = attrib_find_info(path, &info);
        if (status != FAT_OK) {
            app_print_fat_error("ATTRIB", path, status);
            app_exit(1);
            return;
        }
        attrib_print(info.attributes);
        app_putc(' ');
        app_puts(info.filename);
        app_putc('\n');
        app_exit_success();
        return;
    }

    status = app_fat_set_attributes(path, set_mask, clear_mask);
    if (status != FAT_OK) {
        app_print_fat_error("ATTRIB", path, status);
        app_exit(1);
        return;
    }
    app_exit_success();
}
