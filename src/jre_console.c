#include "jre_util.h"
#include "bios.h"

void jre_console_putc(char c) {
    if (c == '\n') {
        bios_console_putc('\r');
    }
    bios_console_putc(c);
}

void jre_console_puts(const char* s) {
    while (*s != '\0') {
        jre_console_putc(*s++);
    }
}

void jre_console_put_hex8(unsigned char value) {
    unsigned char nibble;

    nibble = (unsigned char)((value >> 4) & 0x0F);
    jre_console_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));

    nibble = (unsigned char)(value & 0x0F);
    jre_console_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));
}

void jre_console_put_hex16(unsigned int value) {
    jre_console_put_hex8((unsigned char)(value >> 8));
    jre_console_put_hex8((unsigned char)value);
}

void jre_console_dump_byte(const char* name, unsigned char value) {
    jre_console_puts(name);
    jre_console_putc('=');
    jre_console_put_hex8(value);
    jre_console_putc(' ');
}

void jre_console_dump_pair(const char* name, unsigned int value) {
    jre_console_puts(name);
    jre_console_putc('=');
    jre_console_put_hex16(value);
    jre_console_putc(' ');
}

void jre_console_getline(char* buffer, int maxlen) {
    int i = 0;

    while (i < maxlen - 1) {
        char c = bios_console_getc();

        if (c == '\r' || c == '\n') {
            jre_console_putc('\n');
            break;
        }

        if (c == 8 || c == 127) {
            if (i > 0) {
                i--;
                jre_console_puts("\b \b");
            }
            continue;
        }

        buffer[i++] = c;
        jre_console_putc(c);
    }

    buffer[i] = '\0';
}
