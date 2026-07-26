#include "app_common.h"
#include "app_fat_write.h"
#include "block_device.h"

static char app_dst_path_buffer[OS_PATH_MAX];

static fat_status_t app_fat_copy_prepare(void) {
    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        return FAT_ERR_MEDIA;
    }
    if (block_device_init() != BD_OK) {
        return FAT_ERR_MEDIA;
    }
    return fat_init();
}

fat_status_t app_fat_copy_file_new(const char* src_path, const char* dst_path) {
    unsigned char handle;
    fat_status_t status;

    status = app_file_open_read(src_path, &handle);
    if (status != FAT_OK) {
        return status;
    }

    if (!app_path_resolve(dst_path, app_dst_path_buffer, sizeof(app_dst_path_buffer), 1)) {
        status = FAT_ERR_NOTFOUND;
    } else {
        status = app_fat_copy_prepare();
        if (status == FAT_OK) {
            status = fat_copy_stream_new_path(app_dst_path_buffer, handle);
        }
    }
    app_file_close(handle);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}
