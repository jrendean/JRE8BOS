#include "app_common.h"
#include "app_status.h"

#define LOAD_BUFFER_SIZE 64

static unsigned char load_buffer[LOAD_BUFFER_SIZE];

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;
    unsigned int address;
    unsigned int bytes_read;
    unsigned int offset = 0;
    unsigned int i;
    unsigned char handle;

    if (argc != 3) {
        app_puts("Usage: load <filename> <addr>\n");
        app_exit(1);
        return;
    }
    if (!app_parse_address_arg(argv[2], &address)) {
        app_puts("LOAD: bad address\n");
        app_exit(1);
        return;
    }

    status = app_file_open_read(argv[1], &handle);
    if (status != FAT_OK) {
        app_print_fat_error("LOAD", argv[1], status);
        app_exit(1);
        return;
    }

    do {
        status = app_file_read(handle, load_buffer, sizeof(load_buffer), &bytes_read);
        if (status != FAT_OK) {
            app_file_close(handle);
            app_print_fat_error("LOAD", argv[1], status);
            app_exit(1);
            return;
        }

        for (i = 0; i < bytes_read; i++) {
            ((unsigned char*)address)[offset + i] = load_buffer[i];
        }
        offset += bytes_read;
    } while (bytes_read != 0);

    app_file_close(handle);
    app_puts("Loaded ");
    app_put_dec16(offset);
    app_puts(" bytes to $");
    app_put_hex16(address);
    app_putc('\n');
    app_exit_success();
}
