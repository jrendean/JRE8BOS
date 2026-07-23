#include "console.h"
#include "boot_services.h"

static unsigned char console_output = CONSOLE_OUTPUT_SERIAL;

void console_init(void) {
    boot_console_init();
    console_output = CONSOLE_OUTPUT_SERIAL;
}

unsigned char console_probe_vera(void) {
    unsigned char old_value = boot_vera_read_reg(0x00);
    unsigned char read_value;

    boot_vera_write_reg(0x00, 0x12);
    read_value = boot_vera_read_reg(0x00);
    boot_vera_write_reg(0x00, old_value);

    return (unsigned char)(read_value == 0x12);
}

unsigned char console_autodetect_output(void) {
    if (console_probe_vera()) {
        return console_set_output(CONSOLE_OUTPUT_BOTH);
    }

    return 0;
}

unsigned char console_set_output(unsigned char output) {
    if (output != CONSOLE_OUTPUT_SERIAL &&
        output != CONSOLE_OUTPUT_VERA &&
        output != CONSOLE_OUTPUT_BOTH) {
        return 0;
    }

    if (output == CONSOLE_OUTPUT_VERA || output == CONSOLE_OUTPUT_BOTH) {
        boot_vera_init();
    }

    console_output = output;
    return 1;
}

void console_putc(char c) {
    if (c == '\n') {
        if (console_output == CONSOLE_OUTPUT_SERIAL || console_output == CONSOLE_OUTPUT_BOTH) {
            boot_console_putc('\r');
        }
    }
    if (console_output == CONSOLE_OUTPUT_SERIAL || console_output == CONSOLE_OUTPUT_BOTH) {
        boot_console_putc(c);
    }
    if (console_output == CONSOLE_OUTPUT_VERA || console_output == CONSOLE_OUTPUT_BOTH) {
        boot_vera_putc(c);
    }
}

void console_puts(const char* s) {
    while (*s != '\0') {
        console_putc(*s++);
    }
}

void console_put_hex8(unsigned char value) {
    unsigned char nibble;

    nibble = (unsigned char)((value >> 4) & 0x0F);
    console_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));

    nibble = (unsigned char)(value & 0x0F);
    console_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));
}

void console_put_hex16(unsigned int value) {
    console_put_hex8((unsigned char)(value >> 8));
    console_put_hex8((unsigned char)value);
}

void console_put_dec32(unsigned long value) {
    static const unsigned long divisors[] = {
        1000000000UL,
        100000000UL,
        10000000UL,
        1000000UL,
        100000UL,
        10000UL,
        1000UL,
        100UL,
        10UL
    };
    unsigned char i;
    unsigned char started = 0;

    for (i = 0; i < sizeof(divisors) / sizeof(divisors[0]); i++) {
        unsigned char digit = 0;
        while (value >= divisors[i]) {
            value -= divisors[i];
            digit++;
        }
        if (digit != 0 || started) {
            console_putc((char)('0' + digit));
            started = 1;
        }
    }

    console_putc((char)('0' + (unsigned char)value));
}

void console_put_dec16(unsigned int value) {
    console_put_dec32((unsigned long)value);
}

#if !defined(JRE8BOS_SYSTEM)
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
#endif

void console_getline(char* buffer, int maxlen) {
    int i = 0;

    while (i < maxlen - 1) {
        char c = boot_console_getc();

        if (c == '\r' || c == '\n') {
            console_putc('\n');
            break;
        }

        if (c == 8 || c == 127) {
            if (i > 0) {
                i--;
                console_puts("\b \b");
            }
            continue;
        }

        buffer[i++] = c;
        console_putc(c);
    }

    buffer[i] = '\0';
}
