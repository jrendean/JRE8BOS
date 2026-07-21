#include "sys_util.h"
#include "console.h"

void sys_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length) {
    unsigned int offset = 0;
    unsigned int i;
    unsigned int line_count;

    while (offset < length) {
        line_count = length - offset;
        if (line_count > 16) {
            line_count = 16;
        }

        console_putc('$');
        console_put_hex16(address + offset);
        console_putc(':');
        for (i = 0; i < line_count; i++) {
            console_putc(' ');
            console_put_hex8(data[offset + i]);
        }
        for (i = line_count; i < 16; i++) {
            console_puts("   ");
        }

        console_puts("  |");
        for (i = 0; i < line_count; i++) {
            unsigned char ch = data[offset + i];
            console_putc((char)((ch >= 0x20 && ch <= 0x7E) ? ch : '.'));
        }
        console_puts("|\n");
        offset += line_count;
    }
}
