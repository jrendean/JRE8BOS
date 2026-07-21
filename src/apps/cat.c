#include "app_common.h"
#include "app_status.h"

#define CAT_BUFFER_SIZE 64

static unsigned char cat_buffer[CAT_BUFFER_SIZE];

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int i;
    unsigned char last_char = '\0';

    if (argc != 2) {
        app_puts("Usage: cat <filename>\n");
        app_exit(1);
        return;
    }

    status = app_file_open_read(argv[1]);
    if (status != FAT_OK) {
        app_puts("CAT: ");
        app_puts(app_fat_status_text(status));
        app_putc('\n');
        app_exit(1);
        return;
    }

    do {
        status = app_file_read(cat_buffer, sizeof(cat_buffer), &bytes_read);
        if (status != FAT_OK) {
            app_file_close();
            app_puts("CAT: ");
            app_puts(app_fat_status_text(status));
            app_putc('\n');
            app_exit(1);
            return;
        }

        for (i = 0; i < bytes_read; i++) {
            last_char = cat_buffer[i];
            app_putc((char)last_char);
        }
    } while (bytes_read != 0);

    app_file_close();
    if (last_char != '\0' && last_char != '\n') {
        app_putc('\n');
    }
    app_exit_success();
}
