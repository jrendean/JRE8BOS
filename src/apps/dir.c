#include "app_common.h"
#include "app_path.h"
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

static unsigned char dir_size_digits(unsigned long size) {
    unsigned char digits = 1;

    while (size >= 10UL) {
        size /= 10UL;
        digits++;
    }
    return digits;
}

static void dir_print_size_field(unsigned long size) {
    unsigned char digits = dir_size_digits(size);

    while (digits < 6) {
        app_putc(' ');
        digits++;
    }
    dir_print_size(size);
}

static void dir_print_2digits(unsigned char value) {
    app_putc((char)('0' + (value / 10)));
    app_putc((char)('0' + (value % 10)));
}

static void dir_print_4digits(unsigned int value) {
    unsigned int divisor = 1000;

    while (divisor != 0) {
        app_putc((char)('0' + (value / divisor) % 10));
        divisor /= 10;
    }
}

static void dir_print_timestamp(unsigned int date, unsigned int time) {
    unsigned int year = 1980 + ((date >> 9) & 0x7F);
    unsigned char month = (unsigned char)((date >> 5) & 0x0F);
    unsigned char day = (unsigned char)(date & 0x1F);
    unsigned char hour = (unsigned char)((time >> 11) & 0x1F);
    unsigned char minute = (unsigned char)((time >> 5) & 0x3F);

    dir_print_4digits(year);
    app_putc('-');
    dir_print_2digits(month);
    app_putc('-');
    dir_print_2digits(day);
    app_putc(' ');
    dir_print_2digits(hour);
    app_putc(':');
    dir_print_2digits(minute);
}

static void dir_print_entry(const os_file_info_t* info) {
    dir_print_timestamp(info->write_date, info->write_time);
    app_putc(' ');
    if (info->is_dir) {
        app_puts("<DIR> ");
    } else {
        dir_print_size_field(info->file_size);
    }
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

static unsigned char dir_is_verbose_arg(const char* arg) {
    if (arg[0] != '/') {
        return 0;
    }
    if (arg[1] != 'v' && arg[1] != 'V') {
        return 0;
    }

    return (unsigned char)(arg[2] == '\0');
}

static unsigned char dir_is_dirs_only_arg(const char* arg) {
    if (arg[0] != '/') {
        return 0;
    }
    if (arg[1] != 'a' && arg[1] != 'A') {
        return 0;
    }
    if (arg[2] == ':' && (arg[3] == 'd' || arg[3] == 'D') && arg[4] == '\0') {
        return 1;
    }
    if ((arg[2] == 'd' || arg[2] == 'D') && arg[3] == '\0') {
        return 1;
    }

    return 0;
}

static void dir_print_header(const char* dirname) {
    app_puts("A:");
    if (dirname[0] != '\0') {
        app_puts(dirname);
    }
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
    char dirname[OS_PATH_MAX];
    char pattern[FAT_MAX_FILENAME];
    const char* arg = "";
    unsigned char verbose = 0;
    unsigned char dirs_only = 0;
    unsigned char arg_idx;
    unsigned char fallback_file_pattern = 0;
    unsigned char header_printed = 0;

    if (argc > 4) {
        app_puts("Usage: dir [/v] [/ad] [A:][DIR|PATTERN]\n");
        app_exit(1);
        return;
    }
    for (arg_idx = 1; arg_idx < argc; arg_idx++) {
        if (dir_is_verbose_arg(argv[arg_idx])) {
            verbose = 1;
        } else if (dir_is_dirs_only_arg(argv[arg_idx])) {
            dirs_only = 1;
        } else if (arg[0] == '\0') {
            arg = argv[arg_idx];
        } else {
            app_puts("Usage: dir [/v] [/ad] [A:][DIR|PATTERN]\n");
            app_exit(1);
            return;
        }
    }
    if (arg[0] != '\0' && !app_has_wildcard(arg)) {
        if (!app_path_normalize(arg, dirname, sizeof(dirname))) {
            app_puts("DIR: bad path\n");
            app_exit(1);
            return;
        }
        app_strcopy(pattern, "*", sizeof(pattern));
        status = app_dir_open(dirname);
        if (status == FAT_ERR_NOTFOUND) {
            if (!app_path_split_dir_pattern(arg, dirname, sizeof(dirname), pattern, sizeof(pattern))) {
                app_puts("DIR: bad path\n");
                app_exit(1);
                return;
            }
            status = app_dir_open(dirname);
            fallback_file_pattern = 1;
        }
    } else {
        if (!app_path_split_dir_pattern(arg, dirname, sizeof(dirname), pattern, sizeof(pattern))) {
            app_puts("DIR: bad path\n");
            app_exit(1);
            return;
        }
        status = app_dir_open(dirname);
    }
    if (status != FAT_OK) {
        app_print_fat_error("DIR", dirname, status);
        app_exit(1);
        return;
    }

    if (!fallback_file_pattern) {
        dir_print_header(dirname);
        header_printed = 1;
    }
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
        if (dirs_only && !info.is_dir) {
            continue;
        }

        if (!header_printed) {
            dir_print_header(dirname);
            header_printed = 1;
        }
        dir_print_entry(&info);
        printed++;
    }

    app_dir_close();
    if (fallback_file_pattern && printed == 0) {
        app_print_fat_error("DIR", arg, FAT_ERR_NOTFOUND);
        app_exit(1);
        return;
    }
    app_put_dec16(printed);
    app_puts(" entries\n");
    if (verbose) {
        dir_print_media_info();
    }
    app_exit_success();
}
