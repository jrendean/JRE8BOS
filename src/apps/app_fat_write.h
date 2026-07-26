#ifndef APP_FAT_WRITE_H
#define APP_FAT_WRITE_H

#include "fat_read.h"

fat_status_t app_fat_create_file_zero(const char* path);
fat_status_t app_fat_delete_file_zero(const char* path);
fat_status_t app_fat_rename_file(const char* old_path, const char* new_filename);
fat_status_t app_fat_set_attributes(const char* path, unsigned char set_mask, unsigned char clear_mask);
fat_status_t app_fat_write_file_new(const char* path, const unsigned char* data, unsigned int length);
fat_status_t app_fat_write_file_replace(const char* path, const unsigned char* data, unsigned int length);
fat_status_t app_fat_append_file(const char* path, const unsigned char* data, unsigned int length);
fat_status_t app_fat_copy_file_new(const char* src_path, const char* dst_path);
fat_status_t app_fat_mkdir(const char* path);
fat_status_t app_fat_rmdir(const char* path);
fat_status_t app_fat_set_volume_label(const char* label);

#endif
