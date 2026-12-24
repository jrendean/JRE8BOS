#include "sys_util.h"

#if !defined(JRE8BOS_NATIVE_STRINGS) || !defined(__CC65__)
int sys_strcmp(const char* a, const char* b) {
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

char* sys_strchr(char* s, char c) {
    do {
        if (*s == c) {
            return s;
        }
    } while (*s++ != '\0');
    return 0;
}

unsigned int sys_strlen(const char* s) {
    unsigned int len = 0;

    while (*s++ != '\0') {
        len++;
    }
    return len;
}
#endif

char* sys_strncpy(char* dst, const char* src, unsigned int max_len) {
    char* out = dst;

    while (max_len != 0 && *src != '\0') {
        *dst++ = *src++;
        max_len--;
    }
    while (max_len != 0) {
        *dst++ = '\0';
        max_len--;
    }
    return out;
}

void sys_strcopy(char* dst, const char* src, unsigned int max_len) {
    if (max_len == 0) {
        return;
    }

    while (max_len > 1 && *src != '\0') {
        *dst++ = *src++;
        max_len--;
    }
    *dst = '\0';
}

char sys_ascii_upper_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }
    return c;
}

unsigned char sys_has_wildcard(const char* s) {
    while (*s != '\0') {
        if (*s == '*' || *s == '?') {
            return 1;
        }
        s++;
    }

    return 0;
}

unsigned char sys_wildcard_match(const char* pattern, const char* text) {
    const char* star = 0;
    const char* retry = 0;

    while (*text != '\0') {
        if (*pattern == '*') {
            star = pattern++;
            retry = text;
            continue;
        }
        if (*pattern == '?' ||
            sys_ascii_upper_char(*pattern) == sys_ascii_upper_char(*text)) {
            pattern++;
            text++;
            continue;
        }
        if (star != 0) {
            pattern = star + 1;
            text = ++retry;
            continue;
        }
        return 0;
    }

    while (*pattern == '*') {
        pattern++;
    }
    return (unsigned char)(*pattern == '\0');
}
