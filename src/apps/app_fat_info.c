#include "app_common.h"
#include "app_fat_info.h"
#include "block_device.h"

static fat_status_t app_fat_info_prepare(void) {
    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        return FAT_ERR_MEDIA;
    }
    if (block_device_init() != BD_OK) {
        return FAT_ERR_MEDIA;
    }
    return fat_init();
}

fat_status_t app_fat_get_volume_label(char* label, unsigned int max_len) {
    fat_status_t status = app_fat_info_prepare();
    if (status != FAT_OK) {
        return status;
    }
    return fat_get_volume_label(label, max_len);
}

fat_status_t app_fat_get_media_info(fat_media_info_t* info) {
    fat_status_t status = app_fat_info_prepare();
    if (status != FAT_OK) {
        return status;
    }
    return fat_get_media_info(info);
}
