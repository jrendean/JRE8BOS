#include "app_common.h"
#include "app_control.h"
#include "app_status.h"

#include "app_crc32.h"

/* Read one sector at a time to avoid repeating FAT and SPI work for partial
 * sector requests. Poll for cancellation between reads. */
static unsigned char file_bytes[512];

void transient_main(void) {
    char args[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    unsigned char crc[4] = {255, 255, 255, 255};
    unsigned char handle;
    unsigned int count, i;
    fat_status_t status;

    if (app_get_args(args, argv, APP_MAX_ARGS) != 2) {
        app_puts("Usage: CRC32 <filename>\n");
        app_exit(1);
        return;
    }
    status = app_file_open_read(argv[1], &handle);
    if (status != FAT_OK) {
        app_print_fat_error("CRC32", argv[1], status);
        app_exit(1);
        return;
    }
    for (;;) {
        if (app_control_poll_abort()) {
            app_file_close(handle);
            app_puts("CRC32: aborted\n");
            app_exit(1);
            return;
        }
        status = app_file_read(handle, file_bytes, sizeof(file_bytes), &count);
        if (status != FAT_OK || count == 0) break;
        for (i = 0; i < count; ++i) {
            crc[0] ^= file_bytes[i];
            step_nibble(crc);
            step_nibble(crc);
        }
    }
    app_file_close(handle);
    if (status != FAT_OK) {
        app_print_fat_error("CRC32", argv[1], status);
        app_exit(1);
        return;
    }
    for (i = sizeof(crc); i != 0; --i) app_put_hex8((unsigned char)(crc[i - 1] ^ 255));
    app_puts("  ");
    app_puts(argv[1]);
    app_putc('\n');
    app_exit_success();
}
