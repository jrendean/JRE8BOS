#include "app_common.h"
#include "app_fat_write.h"

fat_status_t app_fat_create_file_zero(const char* path) {
    return os->fat_create_file_zero(path);
}
