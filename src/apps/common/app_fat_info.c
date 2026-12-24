#include "app_common.h"
#include "app_fat_info.h"
#include "app_fat_prepare.h"

fat_status_t app_fat_get_volume_label(char* label, unsigned int max_len) {
    fat_status_t status = app_fat_prepare();
    if (status != FAT_OK) {
        return status;
    }
    return fat_get_volume_label(label, max_len);
}

fat_status_t app_fat_get_media_info(fat_media_info_t* info) {
    fat_status_t status = app_fat_prepare();
    if (status != FAT_OK) {
        return status;
    }
    return fat_get_media_info(info);
}
