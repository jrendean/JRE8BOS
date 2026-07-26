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

fat_status_t app_fat_write_file_new(const char* path, const unsigned char* data, unsigned int length) {
    fat_status_t status = app_fat_write_prepare();
    if (status != FAT_OK) {
        return status;
    }
    if (!app_path_resolve(path, app_path_buffer, sizeof(app_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_write_file_new_path(app_path_buffer, data, length);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}

fat_status_t app_fat_write_file_replace(const char* path, const unsigned char* data, unsigned int length) {
    fat_status_t status = app_fat_write_prepare();
    if (status != FAT_OK) {
        return status;
    }
    if (!app_path_resolve(path, app_path_buffer, sizeof(app_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_write_file_replace_path(app_path_buffer, data, length);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}

fat_status_t app_fat_append_file(const char* path, const unsigned char* data, unsigned int length) {
    fat_status_t status = app_fat_write_prepare();
    if (status != FAT_OK) {
        return status;
    }
    if (!app_path_resolve(path, app_path_buffer, sizeof(app_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_append_file_path(app_path_buffer, data, length);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}
