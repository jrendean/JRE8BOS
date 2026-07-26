#include "app_common.h"
#include "app_fat_write.h"
#include "block_device.h"

static char app_path_buffer[OS_PATH_MAX];

static fat_status_t app_fat_write_prepare(void) {
    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        return FAT_ERR_MEDIA;
    }
    if (block_device_init() != BD_OK) {
        return FAT_ERR_MEDIA;
    }
    return fat_init();
}

fat_status_t app_fat_create_file_zero(const char* path) {
    fat_status_t status = app_fat_write_prepare();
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
