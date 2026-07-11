#include "sys_util.h"

int sys_strcmp(const char* a, const char* b) {
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

char* sys_strchr(char* s, char c) {
    while (*s != '\0') {
        if (*s == c) {
            return s;
        }
        s++;
    }
    return 0;
}

unsigned int sys_strlen(const char* s) {
    unsigned int len = 0;

    while (*s++ != '\0') {
        len++;
    }
    return len;
}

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
