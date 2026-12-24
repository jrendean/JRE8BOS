#include "app_fat_prepare.h"
#include "block_device.h"
/* One implementation for mutation/info adapters. Preserve the established
 * error mapping and mount order; consolidation must not alter commit boundaries. */
fat_status_t app_fat_prepare(void) {
    if(!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) return FAT_ERR_MEDIA;
    if(block_device_init()!=BD_OK) return FAT_ERR_MEDIA;
    return fat_init();
}
