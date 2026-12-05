#include "app_common.h"
#include "app_fat_write.h"
#include "app_fat_prepare.h"

fat_status_t app_fat_set_volume_label(const char* label) {
    fat_status_t status;

    status = app_fat_prepare();
    if (status != FAT_OK) {
        return status;
    }

    status = fat_set_volume_label(label);
    if (status == FAT_OK) {
        app_fat_invalidate_media_cache();
    }
    return status;
}
