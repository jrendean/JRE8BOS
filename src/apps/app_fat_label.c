#include "app_common.h"
#include "app_fat_write.h"
#include "block_device.h"

fat_status_t app_fat_set_volume_label(const char* label) {
    fat_status_t status;

    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        return FAT_ERR_MEDIA;
    }
    if (block_device_init() != BD_OK) {
        return FAT_ERR_MEDIA;
    }
    status = fat_init();
    if (status != FAT_OK) {
        return status;
    }

    status = fat_set_volume_label(label);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}
