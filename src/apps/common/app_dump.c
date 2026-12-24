#include "app_common.h"

void app_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length) {
    unsigned int i;
    unsigned int line_offset;
    unsigned char value;

    for (i = 0; i < length; i += 16) {
        app_putc('$');
        app_put_hex16((unsigned int)(address + i));
        app_puts(":");

        for (line_offset = 0; line_offset < 16; line_offset++) {
            app_putc(' ');
            if (i + line_offset < length) {
                app_put_hex8(data[i + line_offset]);
            } else {
                app_puts("  ");
            }
        }

        app_puts("  |");
        for (line_offset = 0; line_offset < 16 && i + line_offset < length; line_offset++) {
            value = data[i + line_offset];
            app_putc((char)((value >= 32 && value <= 126) ? value : '.'));
        }
        app_puts("|\n");
        /* Do not wrap the 16-bit row offset after a final partial row near
         * 65535 bytes. Small buffered consumers retain identical formatting. */
        if (length - i <= 16) break;
    }
}
