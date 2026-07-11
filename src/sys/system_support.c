#include "bios.h"
#include "sys_util.h"
#include "block_device.h"
#include "fat_read.h"

block_device_status_t block_device_init(void) {
    return bios_block_init();
}

unsigned char block_device_set_backend(block_device_backend_t backend) {
    return bios_block_set_backend(backend);
}

fat_status_t fat_init(void) {
    return bios_fat_init();
}

fat_status_t fat_find_file(const char* filename, fat_dirent_t* entry) {
    return bios_fat_find_file(filename, entry);
}

fat_status_t fat_find_file_in_dir(const char* dirname, const char* filename, fat_dirent_t* entry) {
    return bios_fat_find_file_in_dir(dirname, filename, entry);
}

fat_status_t fat_read_file_bytes(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read) {
    return bios_fat_read_file_bytes(entry, offset, buffer, max_bytes, bytes_read);
}

fat_status_t fat_list_files(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count) {
    return bios_fat_list_files(entries, max_entries, count);
}

int strcmp(const char* a, const char* b) {
    return sys_strcmp(a, b);
}

char* strncpy(char* dst, const char* src, unsigned int max_len) {
    return sys_strncpy(dst, src, max_len);
}
