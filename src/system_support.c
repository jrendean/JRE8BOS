#include "bios.h"
#include "console.h"
#include "jre_util.h"
#include "block_device.h"
#include "fat_read.h"

#if !defined(SYSTEM_CORE_ONLY)
void console_init(void) {
    bios_console_init();
}
#endif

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

#if !defined(SYSTEM_CORE_ONLY)
void console_dump_byte(const char* name, unsigned char value) {
    jre_console_dump_byte(name, value);
}

void console_dump_pair(const char* name, unsigned int value) {
    jre_console_dump_pair(name, value);
}
#endif

void console_getline(char* buffer, int maxlen) {
    jre_console_getline(buffer, maxlen);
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

fat_status_t fat_find_file_in_dir(const char* dirname, const char* filename, fat_dirent_t* entry) {
    return bios_fat_find_file_in_dir(dirname, filename, entry);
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
    return jre_strcmp(a, b);
}

#if !defined(SYSTEM_CORE_ONLY)
unsigned int strlen(const char* s) {
    return jre_strlen(s);
}
#endif

char* strncpy(char* dst, const char* src, unsigned int max_len) {
    return jre_strncpy(dst, src, max_len);
}
