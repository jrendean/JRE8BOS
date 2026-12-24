#ifndef APP_FAT_PREPARE_H
#define APP_FAT_PREPARE_H
#include "fat_read.h"
/* Mount the app-linked writer's private FAT state. Do not cache this across
 * calls, move it into the resident filesystem, or poll midway through a write.
 * Each COM/overlay has its own transport and scratch-buffer lifetime. */
fat_status_t app_fat_prepare(void);
#endif
