#include "app_common.h"
#include "app_fat_write.h"
#include "app_fat_prepare.h"

static char app_dst_path_buffer[OS_PATH_MAX];
static char app_src_path_buffer[OS_PATH_MAX];

fat_status_t app_fat_copy_file_new(const char* src_path, const char* dst_path) {
    return app_fat_copy_file(src_path, dst_path, 0, 0);
}

fat_status_t app_fat_copy_file(const char* src_path, const char* dst_path,
    unsigned char replace, fat_cancel_fn cancel) {
    unsigned char handle;
    fat_status_t status;

    status = app_file_open_read(src_path, &handle);
    if (status != FAT_OK) {
        return status;
    }

    if (!app_path_resolve(dst_path, app_dst_path_buffer, sizeof(app_dst_path_buffer), 1) ||
        !app_path_resolve(src_path, app_src_path_buffer, sizeof(app_src_path_buffer), 1)) {
        status = FAT_ERR_NOTFOUND;
    } else {
        status = app_fat_prepare();
        if (status == FAT_OK) {
            status = fat_copy_stream_path(app_src_path_buffer, app_dst_path_buffer, handle, replace, cancel);
        }
    }
    app_file_close(handle);
    /* Errors may follow publication/cleanup or allocation rollback. */
    app_fat_invalidate_media_cache();
    return status;
}
