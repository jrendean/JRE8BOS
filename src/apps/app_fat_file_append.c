#include "app_common.h"
#include "app_fat_write.h"

/* Shared mount/transport preparation is owned by app_fat_file_write.c. */
fat_status_t app_fat_file_write_prepare(void);

fat_status_t app_fat_append_file(const char* path, const unsigned char* data, unsigned int length) {
    char app_path_buffer[OS_PATH_MAX];
    fat_status_t status = app_fat_file_write_prepare();
    if (status != FAT_OK) return status;
    if (!app_path_resolve(path, app_path_buffer, sizeof(app_path_buffer), 1)) return FAT_ERR_NOTFOUND;
    status = fat_append_file_path(app_path_buffer, data, length);
    if (status == FAT_OK) app_fat_invalidate_media_cache();
    return status;
}
