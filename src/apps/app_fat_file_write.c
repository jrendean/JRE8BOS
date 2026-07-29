#include "app_common.h"
#include "app_fat_write.h"

fat_status_t app_fat_write_file_replace(const char* path, const unsigned char* data, unsigned int length) {
    return os->fat_write_file_replace(path, data, length);
}

fat_status_t app_fat_append_file(const char* path, const unsigned char* data, unsigned int length) {
    return os->fat_append_file(path, data, length);
}
