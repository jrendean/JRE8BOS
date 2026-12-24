#ifndef APP_FAT_INFO_H
#define APP_FAT_INFO_H

#include "fat_read.h"

fat_status_t app_fat_get_volume_label(char* label, unsigned int max_len);
fat_status_t app_fat_get_media_info(fat_media_info_t* info);

#endif
