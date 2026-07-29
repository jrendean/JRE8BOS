#include "app_common.h"
#include "app_fat_info.h"
#include "app_fat_write.h"
#include "app_status.h"

static char label[12];

static void label_print_size(unsigned long size) {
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

static unsigned char label_is_verbose_arg(const char* arg) {
    if (arg[0] != '/') {
        return 0;
    }
    if (arg[1] != 'v' && arg[1] != 'V') {
        return 0;
    }

    return (unsigned char)(arg[2] == '\0');
}

static fat_status_t label_print_volume_label(void) {
    fat_status_t status = app_fat_get_volume_label(label, sizeof(label));

    if (status == FAT_OK) {
        app_puts("A: ");
        if (label[0]) {
            app_puts(label);
        } else {
            app_puts("<empty>");
        }
        app_putc('\n');
        return FAT_OK;
    }

    if (status == FAT_ERR_NOTFOUND) {
        app_puts("A: <none>\n");
        return FAT_OK;
    }

    app_print_fat_error("LABEL", "", status);
    return status;
}

static fat_status_t label_print_media_info(void) {
    fat_media_info_t media;
    fat_status_t status;
    unsigned long cluster_bytes;
    unsigned long total_bytes;
    unsigned long free_bytes;
    unsigned long used_bytes;

    status = app_fat_get_media_info(&media);
    if (status != FAT_OK) {
        app_print_fat_error("LABEL", "media", status);
        return status;
    }

    cluster_bytes = (unsigned long)media.bytes_per_sector *
                    (unsigned long)media.sectors_per_cluster;
    total_bytes = cluster_bytes * (unsigned long)media.cluster_count;
    free_bytes = cluster_bytes * (unsigned long)media.free_clusters;
    used_bytes = total_bytes >= free_bytes ? total_bytes - free_bytes : 0;

    app_puts("FAT");
    app_put_dec16(media.fat_bits);
    app_puts(media.high_capacity ? " SDHC\n" : " SDSC\n");

    app_puts("Cluster ");
    label_print_size(cluster_bytes);
    app_puts(" bytes\n");
    app_puts("Total ");
    label_print_size(total_bytes);
    app_puts(" bytes\n");
    app_puts("Free ");
    label_print_size(free_bytes);
    app_puts(" bytes\n");
    app_puts("Used ");
    label_print_size(used_bytes);
    app_puts(" bytes\n");
    return FAT_OK;
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;

    if (argc > 2) {
        app_puts("Usage: label [/v|name]\n");
        app_exit(1);
        return;
    }

    if (argc == 2) {
        if (label_is_verbose_arg(argv[1])) {
            status = label_print_volume_label();
            if (status != FAT_OK) {
                app_exit(1);
                return;
            }
            status = label_print_media_info();
            if (status != FAT_OK) {
                app_exit(1);
                return;
            }
            app_exit_success();
            return;
        }

        status = app_fat_set_volume_label(argv[1]);
        if (status == FAT_OK) {
            app_exit_success();
            return;
        }
        app_print_fat_error("LABEL", argv[1], status);
        app_exit(1);
        return;
    }

    status = label_print_volume_label();
    if (status == FAT_OK) {
        app_exit_success();
        return;
    }
    app_exit(1);
}
