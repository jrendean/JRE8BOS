#ifndef APP_STATUS_H
#define APP_STATUS_H

#include "fat_read.h"

const char* app_fat_status_text(fat_status_t status);
void app_print_fat_error(const char* command, const char* target, fat_status_t status);

#endif
