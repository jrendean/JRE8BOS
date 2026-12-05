#include "app_common.h"
#include "app_fat_write.h"
#include "app_fat_prepare.h"

fat_status_t app_fat_set_attributes(const char* path, unsigned char set_mask, unsigned char clear_mask) {
    char app_path_buffer[OS_PATH_MAX];
    fat_status_t status = app_fat_prepare();
    if (status != FAT_OK) {
        return status;
    }
    if (!app_path_resolve(path, app_path_buffer, sizeof(app_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_set_attributes_path(app_path_buffer, set_mask, clear_mask);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}
