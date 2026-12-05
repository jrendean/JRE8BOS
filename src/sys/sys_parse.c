#include "sys_util.h"

int sys_tokenize(char* cmd, char* argv[], int max_args) {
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

int sys_hex_digit_value(char c) {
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

int sys_parse_hex_byte(const char* s, unsigned char* value) {
    int high = sys_hex_digit_value(s[0]);
    int low;

    /* An empty/invalid first character must not read a second byte. Word
     * parsing reuses this on the terminator of a short hexadecimal string. */
    if (high < 0) return 0;
    low = sys_hex_digit_value(s[1]);
    if (low < 0) {
        return 0;
    }

    *value = (unsigned char)((high << 4) | low);
    return 1;
}

int sys_parse_hex_word(const char* s, unsigned int* value) {
    unsigned char high;
    unsigned char low;

    if (!sys_parse_hex_byte(s, &high) || !sys_parse_hex_byte(s + 2, &low)) {
        return 0;
    }

    *value = ((unsigned int)high << 8) | low;
    return 1;
}

int sys_parse_address_arg(const char* s, unsigned int* value) {
    unsigned int result = 0;
    unsigned char is_hex = 0;

    if (*s == '\0') {
        return 0;
    }
    if (*s == '$') {
        is_hex = 1;
        s++;
        if (*s == '\0') {
            return 0;
        }
    }
    while (*s != '\0') {
        if (is_hex) {
            int digit = sys_hex_digit_value(*s);
            if (digit < 0) {
                return 0;
            }
            if (result > 0x0FFFU) {
                return 0;
            }
            result = (unsigned int)((result << 4) | (unsigned int)digit);
        } else {
            if (*s < '0' || *s > '9') {
                return 0;
            }
            if (result > 6553U || (result == 6553U && *s > '5')) {
                return 0;
            }
            result = (result * 10U) + (unsigned int)(*s - '0');
        }
        s++;
    }

    *value = result;
    return 1;
}

int sys_parse_hex_byte_arg(const char* s, unsigned char* value) {
    unsigned int parsed;

    if (!sys_parse_address_arg(s, &parsed) || parsed > 0xFF) {
        return 0;
    }

    *value = (unsigned char)parsed;
    return 1;
}

int sys_parse_dec_u8_arg(const char* s, unsigned char* value) {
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

int sys_parse_number_arg(const char* s, unsigned int* value) {
    return sys_parse_address_arg(s, value);
}

int sys_parse_number_u8_arg(const char* s, unsigned char* value) {
    unsigned int parsed;

    if (!sys_parse_number_arg(s, &parsed) || parsed > 0xFFU) {
        return 0;
    }

    *value = (unsigned char)parsed;
    return 1;
}
