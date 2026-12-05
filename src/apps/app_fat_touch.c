#include "app_common.h"
#include "app_fat_write.h"
#include "app_fat_prepare.h"

fat_status_t app_fat_create_file_zero(const char* path) {
    char app_path_buffer[OS_PATH_MAX];
    fat_status_t status = app_fat_prepare();

    if (status != FAT_OK) {
        return status;
    }
    if (!app_path_resolve(path, app_path_buffer, sizeof(app_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_create_file_zero_path(app_path_buffer);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}
