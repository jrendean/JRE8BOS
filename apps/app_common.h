#ifndef APP_COMMON_H
#define APP_COMMON_H

#include "bios.h"
#include "transient.h"

#define APP_INPUT_BUFFER TRANSIENT_CMDLINE_MAX
#define APP_MAX_ARGS 16
#define APP_HEX_LINE_BUFFER 64

static void app_putc(char c) {
    if (c == '\n') {
        bios_console_putc('\r');
    }
    bios_console_putc(c);
}

static void app_puts(const char* s) {
    while (*s != '\0') {
        app_putc(*s++);
    }
}

static void app_put_hex8(unsigned char value) {
    unsigned char nibble;

    nibble = (unsigned char)((value >> 4) & 0x0F);
    app_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));

    nibble = (unsigned char)(value & 0x0F);
    app_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));
}

static void app_put_hex16(unsigned int value) {
    app_put_hex8((unsigned char)(value >> 8));
    app_put_hex8((unsigned char)value);
}

static int app_strcmp(const char* a, const char* b) {
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

static char* app_strchr(char* s, char c) {
    while (*s != '\0') {
        if (*s == c) {
            return s;
        }
        s++;
    }
    return 0;
}

static unsigned int app_strlen(const char* s) {
    unsigned int len = 0;

    while (*s++ != '\0') {
        len++;
    }
    return len;
}

static void app_copy(char* dst, const char* src, unsigned int max_len) {
    if (max_len == 0) {
        return;
    }

    while (max_len > 1 && *src != '\0') {
        *dst++ = *src++;
        max_len--;
    }
    *dst = '\0';
}

static int app_tokenize(char* cmd, char* argv[], int max_args) {
    int argc = 0;

    while (*cmd != '\0' && argc < max_args) {
        while (*cmd == ' ' || *cmd == '\t') {
            cmd++;
        }
        if (*cmd == '\0') {
            break;
        }

        argv[argc++] = cmd;
        while (*cmd != '\0' && *cmd != ' ' && *cmd != '\t') {
            cmd++;
        }
        if (*cmd != '\0') {
            *cmd++ = '\0';
        }
    }

    return argc;
}

static int app_get_args(char* buffer, char* argv[], int max_args) {
    app_copy(buffer, transient_command_line, APP_INPUT_BUFFER);
    return app_tokenize(buffer, argv, max_args);
}

static int app_hex_digit_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

static int app_parse_hex_byte(const char* s, unsigned char* value) {
    int high = app_hex_digit_value(s[0]);
    int low = app_hex_digit_value(s[1]);

    if (high < 0 || low < 0) {
        return 0;
    }

    *value = (unsigned char)((high << 4) | low);
    return 1;
}

static int app_parse_hex_word(const char* s, unsigned int* value) {
    unsigned char high;
    unsigned char low;

    if (!app_parse_hex_byte(s, &high) || !app_parse_hex_byte(s + 2, &low)) {
        return 0;
    }

    *value = ((unsigned int)high << 8) | low;
    return 1;
}

static int app_parse_address_arg(const char* s, unsigned int* value) {
    unsigned int result = 0;
    int digits = 0;

    while (*s != '\0') {
        int digit = app_hex_digit_value(*s++);

        if (digit < 0) {
            return 0;
        }

        result = (unsigned int)((result << 4) | (unsigned int)digit);
        digits++;
        if (digits > 4) {
            return 0;
        }
    }

    if (digits == 0) {
        return 0;
    }

    *value = result;
    return 1;
}

static int app_parse_hex_byte_arg(const char* s, unsigned char* value) {
    unsigned int parsed;

    if (!app_parse_address_arg(s, &parsed) || parsed > 0xFF) {
        return 0;
    }

    *value = (unsigned char)parsed;
    return 1;
}

static int app_parse_dec_u8_arg(const char* s, unsigned char* value) {
    unsigned int result = 0;

    if (*s == '\0') {
        return 0;
    }

    while (*s != '\0') {
        if (*s < '0' || *s > '9') {
            return 0;
        }

        result = (result * 10) + (unsigned int)(*s - '0');
        if (result > 255) {
            return 0;
        }
        s++;
    }

    *value = (unsigned char)result;
    return 1;
}

static void app_getline(char* buffer, int maxlen) {
    int i = 0;

    while (i < maxlen - 1) {
        char c = bios_console_getc();

        if (c == '\r' || c == '\n') {
            app_putc('\n');
            break;
        }

        if (c == 8 || c == 127) {
            if (i > 0) {
                i--;
                app_puts("\b \b");
            }
            continue;
        }

        buffer[i++] = c;
        app_putc(c);
    }

    buffer[i] = '\0';
}

static void app_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length) {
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

#endif
