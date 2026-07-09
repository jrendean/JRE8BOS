#include "app_common.h"

static fat_dirent_t media_entries[FAT_MAX_FILES];
static fat_dirent_t media_file_entry;
static char media_volume_label[12];
static unsigned char media_buffer[512];

static const char* fat_status_text(fat_status_t status) {
    switch (status) {
        case FAT_OK:
            return "ok";
        case FAT_ERR_MEDIA:
            return "media";
        case FAT_ERR_FORMAT:
            return "format";
        case FAT_ERR_NOTFOUND:
            return "notfound";
        case FAT_ERR_READ:
            return "read";
    }

    return "unknown";
}

static void media_help(void) {
    app_puts("media label\n");
    app_puts("media dir\n");
    app_puts("media info <filename>\n");
    app_puts("media dump <filename> [len]\n");
}

static void media_label(int argc) {
    fat_status_t status;

    if (argc != 2) {
        app_puts("Usage: media label\n");
        return;
    }

    status = bios_fat_get_volume_label(media_volume_label, sizeof(media_volume_label));
    if (status == FAT_OK) {
        app_puts("VOL: ");
        if (media_volume_label[0]) {
            app_puts(media_volume_label);
        } else {
            app_puts("<empty>");
        }
        app_putc('\n');
    } else if (status == FAT_ERR_NOTFOUND) {
        app_puts("VOL: <none>\n");
    } else {
        app_puts("VOL: ");
        app_puts(fat_status_text(status));
        app_putc('\n');
    }
}

static void media_dir(int argc) {
    fat_status_t status;
    unsigned int count;
    unsigned int i;

    if (argc != 2) {
        app_puts("Usage: media dir\n");
        return;
    }

    status = bios_fat_list_files(media_entries, FAT_MAX_FILES, &count);
    if (status != FAT_OK) {
        app_puts("FAT dir: ");
        app_puts(fat_status_text(status));
        app_putc('\n');
        return;
    }

    app_puts("Files:\n");
    for (i = 0; i < count; i++) {
        if (media_entries[i].is_valid) {
            app_puts("  ");
            app_puts(media_entries[i].filename);
            app_puts(" ");
            app_put_hex16((unsigned int)(media_entries[i].file_size >> 16));
            app_put_hex16((unsigned int)media_entries[i].file_size);
            if (media_entries[i].is_dir) {
                app_puts(" <DIR>");
            }
            app_putc('\n');
        }
    }
}

static void media_info(int argc, char* argv[]) {
    fat_status_t status;

    if (argc != 3) {
        app_puts("Usage: media info <filename>\n");
        return;
    }

    status = bios_fat_find_file(argv[2], &media_file_entry);
    if (status != FAT_OK) {
        app_puts("File not found\n");
        return;
    }

    app_puts(argv[2]);
    app_puts(" size=");
    app_put_hex16((unsigned int)(media_file_entry.file_size >> 16));
    app_put_hex16((unsigned int)media_file_entry.file_size);
    app_puts(" cluster=");
    app_put_hex16(media_file_entry.start_cluster);
    if (media_file_entry.is_dir) {
        app_puts(" dir");
    }
    app_putc('\n');
}

static void media_dump(int argc, char* argv[]) {
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int length = 0x40;

    if (argc != 3 && argc != 4) {
        app_puts("Usage: media dump <filename> [len]\n");
        return;
    }

    if (argc == 4 && !app_parse_address_arg(argv[3], &length)) {
        app_puts("ERR: bad length\n");
        return;
    }

    status = bios_fat_find_file(argv[2], &media_file_entry);
    if (status != FAT_OK) {
        app_puts("File not found\n");
        return;
    }

    if (length > sizeof(media_buffer)) {
        length = sizeof(media_buffer);
    }
    if ((unsigned long)length > media_file_entry.file_size) {
        length = (unsigned int)media_file_entry.file_size;
    }

    status = bios_fat_read_file_bytes(&media_file_entry, 0, media_buffer, length, &bytes_read);
    if (status != FAT_OK) {
        app_puts("Dump failed\n");
        return;
    }
    if (bytes_read < length) {
        length = bytes_read;
    }

    app_puts(argv[2]);
    app_puts(":\n");
    app_dump_memory_bytes(media_buffer, 0, length);
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    if (argc < 2 || app_strcmp(argv[1], "help") == 0) {
        media_help();
        return;
    }

    if (app_strcmp(argv[1], "label") == 0) {
        media_label(argc);
        return;
    }
    if (app_strcmp(argv[1], "dir") == 0) {
        media_dir(argc);
        return;
    }
    if (app_strcmp(argv[1], "info") == 0) {
        media_info(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "dump") == 0) {
        media_dump(argc, argv);
        return;
    }

    app_puts("ERR: unknown media command\n");
}
