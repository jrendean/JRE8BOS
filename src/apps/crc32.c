#include "app_common.h"
#include "app_control.h"
#include "app_status.h"

/* CRC-32/ISO-HDLC, reflected polynomial EDB88320. Each table entry advances
 * the low four bits through four polynomial steps. See docs/ABI.md. */
static const unsigned char crc32_nibble[16][4] = {
    {0x00, 0x00, 0x00, 0x00}, {0x64, 0x10, 0xb7, 0x1d},
    {0xc8, 0x20, 0x6e, 0x3b}, {0xac, 0x30, 0xd9, 0x26},
    {0x90, 0x41, 0xdc, 0x76}, {0xf4, 0x51, 0x6b, 0x6b},
    {0x58, 0x61, 0xb2, 0x4d}, {0x3c, 0x71, 0x05, 0x50},
    {0x20, 0x83, 0xb8, 0xed}, {0x44, 0x93, 0x0f, 0xf0},
    {0xe8, 0xa3, 0xd6, 0xd6}, {0x8c, 0xb3, 0x61, 0xcb},
    {0xb0, 0xc2, 0x64, 0x9b}, {0xd4, 0xd2, 0xd3, 0x86},
    {0x78, 0xe2, 0x0a, 0xa0}, {0x1c, 0xf2, 0xbd, 0xbd}
};
/* Read one sector at a time to avoid repeating FAT and SPI work for partial
 * sector requests. Poll for cancellation between reads. */
static unsigned char file_bytes[512];

/* Least significant byte first. Carry each byte's low nibble into the next
 * lower byte so both 8-bit guests can use native-width operations. */
static void step_nibble(unsigned char* crc) {
    const unsigned char* entry = crc32_nibble[crc[0] & 15];
    crc[0] = (unsigned char)((crc[0] >> 4) | (crc[1] << 4)) ^ entry[0];
    crc[1] = (unsigned char)((crc[1] >> 4) | (crc[2] << 4)) ^ entry[1];
    crc[2] = (unsigned char)((crc[2] >> 4) | (crc[3] << 4)) ^ entry[2];
    crc[3] = (unsigned char)(crc[3] >> 4) ^ entry[3];
}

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
