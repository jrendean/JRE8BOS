#include "app_common.h"
#include "app_status.h"

#define HEXDUMP_BUFFER_SIZE 128

static unsigned char hexdump_buffer[HEXDUMP_BUFFER_SIZE];

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int total = 0;
    unsigned int limit = 0x0100;

    if (argc < 2 || argc > 3) {
        app_puts("Usage: hexdump <filename> [len]\n");
        app_exit(1);
        return;
    }

    if (argc == 3 && !app_parse_number_arg(argv[2], &limit)) {
        app_puts("HEXDUMP: bad length ");
        app_puts(argv[2]);
        app_putc('\n');
        app_exit(1);
        return;
    }

    status = app_file_open_read(argv[1]);
    if (status != FAT_OK) {
        app_puts("HEXDUMP: ");
        app_puts(argv[1]);
        app_putc(' ');
        app_puts(app_fat_status_text(status));
        app_putc('\n');
        app_exit(1);
        return;
    }

    while (total < limit) {
        unsigned int want = limit - total;
        if (want > sizeof(hexdump_buffer)) {
            want = sizeof(hexdump_buffer);
        }

        status = app_file_read(hexdump_buffer, want, &bytes_read);
        if (status != FAT_OK) {
            app_file_close();
            app_puts("HEXDUMP: ");
            app_puts(app_fat_status_text(status));
            app_putc('\n');
            app_exit(1);
            return;
        }
        if (bytes_read == 0) {
            break;
        }

        app_dump_memory_bytes(hexdump_buffer, total, bytes_read);
        total += bytes_read;
    }

    app_file_close();
    app_exit_success();
}
