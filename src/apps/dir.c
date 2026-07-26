#include "app_common.h"
#include "app_status.h"

static void dir_print_size(unsigned long size) {
    static const unsigned long divisors[] = {
        1000000000UL,
        100000000UL,
        10000000UL,
        1000000UL,
        100000UL,
        10000UL,
        1000UL,
        100UL,
        10UL
    };
    unsigned char i;
    unsigned char started = 0;

    for (i = 0; i < sizeof(divisors) / sizeof(divisors[0]); i++) {
        unsigned char digit = 0;
        while (size >= divisors[i]) {
            size -= divisors[i];
            digit++;
        }
        if (digit != 0 || started) {
            app_putc((char)('0' + digit));
            started = 1;
        }
    }

    app_putc((char)('0' + (unsigned char)size));
}

static void dir_print_attrs(unsigned char attributes) {
    app_putc((attributes & FAT_ATTR_READ_ONLY) ? 'R' : '-');
    app_putc((attributes & FAT_ATTR_HIDDEN) ? 'H' : '-');
    app_putc((attributes & FAT_ATTR_SYSTEM) ? 'S' : '-');
    app_putc((attributes & FAT_ATTR_DIRECTORY) ? 'D' : '-');
    app_putc((attributes & FAT_ATTR_ARCHIVE) ? 'A' : '-');
}

static void dir_print_entry(const os_file_info_t* info) {
    if (info->is_dir) {
        app_puts("<DIR> ");
    } else {
        app_puts("FILE  ");
    }
    dir_print_attrs(info->attributes);
    app_putc(' ');
    dir_print_size(info->file_size);
    app_putc(' ');
    app_puts(info->filename);
    app_putc('\n');
}

static void dir_print_media_info(void) {
    fat_media_info_t media;
    fat_status_t status;
    unsigned long cluster_bytes;
    unsigned long total_bytes;
    unsigned long free_bytes;
    unsigned long used_bytes;
    char label[12];

    status = app_fat_get_media_info(&media);
    if (status != FAT_OK) {
        app_print_fat_error("DIR", "media", status);
        return;
    }

    cluster_bytes = (unsigned long)media.bytes_per_sector *
                    (unsigned long)media.sectors_per_cluster;
    total_bytes = cluster_bytes * (unsigned long)media.cluster_count;
    free_bytes = cluster_bytes * (unsigned long)media.free_clusters;
    used_bytes = total_bytes >= free_bytes ? total_bytes - free_bytes : 0;

    app_puts("A:");
    if (app_fat_get_volume_label(label, sizeof(label)) == FAT_OK && label[0] != '\0') {
        app_putc(' ');
        app_puts(label);
    }
    app_puts(" FAT");
    app_put_dec16(media.fat_bits);
    app_puts(media.high_capacity ? " SDHC\n" : " SDSC\n");

    app_puts("Cluster ");
    dir_print_size(cluster_bytes);
    app_puts(" bytes\n");
    app_puts("Total ");
    dir_print_size(total_bytes);
    app_puts(" bytes\n");
    app_puts("Free ");
    dir_print_size(free_bytes);
    app_puts(" bytes\n");
    app_puts("Used ");
    dir_print_size(used_bytes);
    app_puts(" bytes\n");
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

static unsigned char dir_split_dir_pattern(const char* arg,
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

static unsigned char dir_is_verbose_arg(const char* arg) {
    if (arg[0] != '/') {
        return 0;
    }
    if (arg[1] != 'v' && arg[1] != 'V') {
        return 0;
    }

    return (unsigned char)(arg[2] == '\0');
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
    unsigned char verbose = 0;
    unsigned char arg_idx;

    if (argc > 3) {
        app_puts("Usage: dir [/v] [A:][DIR|PATTERN]\n");
        app_exit(1);
        return;
    }
    for (arg_idx = 1; arg_idx < argc; arg_idx++) {
        if (dir_is_verbose_arg(argv[arg_idx])) {
            verbose = 1;
        } else if (arg[0] == '\0') {
            arg = argv[arg_idx];
        } else {
            app_puts("Usage: dir [/v] [A:][DIR|PATTERN]\n");
            app_exit(1);
            return;
        }
    }
    if (!dir_split_dir_pattern(arg, dirname, sizeof(dirname), pattern, sizeof(pattern))) {
        app_puts("DIR: bad path\n");
        app_exit(1);
        return;
    }

    status = app_dir_open(dirname);
    if (status == FAT_ERR_NOTFOUND && argc == 2) {
        const char* path = dir_strip_current_drive(arg);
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
        app_print_fat_error("DIR", dirname, status);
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

        dir_print_entry(&info);
        printed++;
    }

    app_dir_close();
    app_put_dec16(printed);
    app_puts(" entries\n");
    if (verbose) {
        dir_print_media_info();
    }
    app_exit_success();
}
