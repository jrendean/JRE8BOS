#include "app_common.h"
#include "app_fat_write.h"
#include "block_device.h"

fat_status_t app_fat_file_write_prepare(void) {
    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        return FAT_ERR_MEDIA;
    }
    if (block_device_init() != BD_OK) {
        return FAT_ERR_MEDIA;
    }
    return fat_init();
}

#if defined(FAT_FILE_STREAM)
fat_status_t app_fat_write_file_source(const char* path,fat_file_source_fn read,void* context,unsigned int length) {
#else
fat_status_t app_fat_write_file_replace(const char* path, const unsigned char* data, unsigned int length) {
#endif
    char app_path_buffer[OS_PATH_MAX];
    fat_status_t status = app_fat_file_write_prepare();

    if (status != FAT_OK) {
        return status;
    }
    if (!app_path_resolve(path, app_path_buffer, sizeof(app_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
#if defined(FAT_FILE_STREAM)
    status=fat_write_file_replace_source_path(app_path_buffer,read,context,length);
#else
    status = fat_write_file_replace_path(app_path_buffer, data, length);
#endif
    /* An error may follow a committed directory update or partial cleanup. */
    app_fat_invalidate_media_cache();
    return status;
}
