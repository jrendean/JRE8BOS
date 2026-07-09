#include "console.h"
#include "commands.h"
#include "bios.h"
#include "jre_util.h"

void console_init(void) {
    bios_console_init();
}

void console_putc(char c) {
    jre_console_putc(c);
}

void console_puts(const char* s) {
    jre_console_puts(s);
}

void console_put_hex8(unsigned char value) {
    jre_console_put_hex8(value);
}

void console_put_hex16(unsigned int value) {
    jre_console_put_hex16(value);
}

void console_dump_byte(const char* name, unsigned char value) {
    jre_console_dump_byte(name, value);
}

void console_dump_pair(const char* name, unsigned int value) {
    jre_console_dump_pair(name, value);
}

void console_getline(char* buffer, int maxlen) {
    jre_console_getline(buffer, maxlen);
}
