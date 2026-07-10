#include "app_common.h"

void app_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length) {
    unsigned int offset = 0;
    unsigned int i;
    unsigned int line_count;

    while (offset < length) {
        line_count = length - offset;
        if (line_count > 16) {
            line_count = 16;
        }

        app_put_hex16(address + offset);
        app_putc(':');
        for (i = 0; i < line_count; i++) {
            app_putc(' ');
            app_put_hex8(data[offset + i]);
        }
        for (i = line_count; i < 16; i++) {
            app_puts("   ");
        }

        app_puts("  |");
        for (i = 0; i < line_count; i++) {
            unsigned char ch = data[offset + i];
            app_putc((char)((ch >= 0x20 && ch <= 0x7E) ? ch : '.'));
        }
        app_puts("|\n");
        offset += line_count;
    }
}
