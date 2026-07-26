#include "app_common.h"
#include "app_status.h"

#define TYPE_BUFFER_SIZE 64

static unsigned char type_buffer[TYPE_BUFFER_SIZE];

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int i;
    unsigned char handle;
    unsigned char last_char = '\0';

    if (argc != 2) {
        app_puts("Usage: TYPE <filename>\n");
        app_exit(1);
        return;
    }

    status = app_file_open_read(argv[1], &handle);
    if (status != FAT_OK) {
        app_print_fat_error("TYPE", argv[1], status);
        app_exit(1);
        return;
    }

    do {
        status = app_file_read(handle, type_buffer, sizeof(type_buffer), &bytes_read);
        if (status != FAT_OK) {
            app_file_close(handle);
            app_print_fat_error("TYPE", argv[1], status);
            app_exit(1);
            return;
        }

        for (i = 0; i < bytes_read; i++) {
            last_char = type_buffer[i];
            app_putc((char)last_char);
        }
    } while (bytes_read != 0);

    app_file_close(handle);
    if (last_char != '\0' && last_char != '\n') {
        app_putc('\n');
    }
    app_exit_success();
}
