#include "jre_util.h"

void jre_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length) {
    unsigned int offset = 0;
    unsigned int i;
    unsigned int line_count;

    while (offset < length) {
        line_count = length - offset;
        if (line_count > 16) {
            line_count = 16;
        }

        jre_console_put_hex16(address + offset);
        jre_console_putc(':');
        for (i = 0; i < line_count; i++) {
            jre_console_putc(' ');
            jre_console_put_hex8(data[offset + i]);
        }
        for (i = line_count; i < 16; i++) {
            jre_console_puts("   ");
        }

        jre_console_puts("  |");
        for (i = 0; i < line_count; i++) {
            unsigned char ch = data[offset + i];
            jre_console_putc((char)((ch >= 0x20 && ch <= 0x7E) ? ch : '.'));
        }
        jre_console_puts("|\n");
        offset += line_count;
    }
}
