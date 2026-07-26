#include "app_common.h"
#include "app_fat_write.h"
#include "block_device.h"

static char app_path_buffer[OS_PATH_MAX];
static char app_new_name_buffer[OS_PATH_MAX];

static fat_status_t app_fat_write_prepare(void) {
    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        return FAT_ERR_MEDIA;
    }
    if (block_device_init() != BD_OK) {
        return FAT_ERR_MEDIA;
    }
    return fat_init();
}

fat_status_t app_fat_rename_file(const char* old_path, const char* new_filename) {
    fat_status_t status = app_fat_write_prepare();
    if (status != FAT_OK) {
        return status;
    }
    if (!app_path_resolve(new_filename, app_new_name_buffer, sizeof(app_new_name_buffer), 0) ||
        app_path_has_separator(app_new_name_buffer) ||
        app_new_name_buffer[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }
    if (!app_path_resolve(old_path, app_path_buffer, sizeof(app_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_rename_path(app_path_buffer, app_new_name_buffer);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}
