#include "bios.h"
#include "console.h"
#include "block_device.h"
#include "fat_read.h"

#if !defined(SYSTEM_CORE_ONLY)
void console_init(void) {
    bios_console_init();
}
#endif

void console_putc(char c) {
    if (c == '\n') {
        bios_console_putc('\r');
    }
    bios_console_putc(c);
}

void console_puts(const char* s) {
    while (*s != '\0') {
        console_putc(*s++);
    }
}

void console_put_hex8(unsigned char value) {
    unsigned char nibble;

    nibble = (unsigned char)((value >> 4) & 0x0f);
    console_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));

    nibble = (unsigned char)(value & 0x0f);
    console_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));
}

void console_put_hex16(unsigned int value) {
    console_put_hex8((unsigned char)(value >> 8));
    console_put_hex8((unsigned char)value);
}

#if !defined(SYSTEM_CORE_ONLY)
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
        char c = bios_console_getc();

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

block_device_status_t block_device_init(void) {
    return bios_block_init();
}

unsigned char block_device_set_backend(block_device_backend_t backend) {
    return bios_block_set_backend(backend);
}

#if !defined(SYSTEM_CORE_ONLY)
block_device_status_t block_device_read(unsigned int lba, unsigned char* buffer) {
    return bios_block_read(lba, buffer);
}

unsigned char block_device_is_ready(void) {
    return bios_block_is_ready();
}

block_device_backend_t block_device_get_backend(void) {
    return bios_block_get_backend();
}
#endif

fat_status_t fat_init(void) {
    return bios_fat_init();
}

fat_status_t fat_find_file(const char* filename, fat_dirent_t* entry) {
    return bios_fat_find_file(filename, entry);
}

#if !defined(SYSTEM_CORE_ONLY)
fat_status_t fat_read_file(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int* bytes_read) {
    return bios_fat_read_file(entry, offset, buffer, bytes_read);
}
#endif

fat_status_t fat_read_file_bytes(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read) {
    return bios_fat_read_file_bytes(entry, offset, buffer, max_bytes, bytes_read);
}

#if !defined(SYSTEM_CORE_ONLY)
fat_status_t fat_list_files(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count) {
    return bios_fat_list_files(entries, max_entries, count);
}

fat_status_t fat_get_volume_label(char* label, unsigned int max_len) {
    return bios_fat_get_volume_label(label, max_len);
}
#endif

int strcmp(const char* a, const char* b) {
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

#if !defined(SYSTEM_CORE_ONLY)
unsigned int strlen(const char* s) {
    unsigned int len = 0;

    while (*s++ != '\0') {
        len++;
    }
    return len;
}
#endif

char* strncpy(char* dst, const char* src, unsigned int max_len) {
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
