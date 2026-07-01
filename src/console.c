#include "console.h"
#include "commands.h"
#include "platform.h"

void console_init(void) {
    platform_console_init();
}

void console_putc(char c) {
    if (c == '\n') {
        platform_console_putc('\r');
    }
    platform_console_putc(c);
}

void console_puts(const char* s) {
    while (*s) {
        console_putc(*s++);
    }
}

void console_put_hex8(unsigned char value) {
    unsigned char nibble;

    nibble = (unsigned char)((value >> 4) & 0x0f);
    console_putc(nibble < 10 ? '0' + nibble : 'A' + nibble - 10);

    nibble = (unsigned char)(value & 0x0f);
    console_putc(nibble < 10 ? '0' + nibble : 'A' + nibble - 10);
}

void console_put_hex16(unsigned int value) {
    console_put_hex8((unsigned char)(value >> 8));
    console_put_hex8((unsigned char)value);
}

void console_dump_byte(const char* name, unsigned char value) {
    console_puts(name);
    console_putc('=');
    console_put_hex8(value);
    console_putc(' ');
}

void console_dump_pair(const char* name, unsigned int value) {
    console_puts(name);
    console_putc('=');
    console_put_hex16(value);
    console_putc(' ');
}

void console_getline(char* buffer, int maxlen) {
    int i = 0;

    while (i < maxlen - 1) {
        char c = platform_console_getc();

        if (c == '\r' || c == '\n') {
            console_putc('\n');
            break;
        }
       
        if (c == 8 || c == 127) { // backspace
            if (i > 0) {
                i--;
                console_puts("\b \b");
            }
            continue;
        }

        buffer[i++] = c;
        console_putc(c); // echo
    }

    buffer[i] = '\0';
}
