#ifndef APP_FAT_WRITE_H
#define APP_FAT_WRITE_H

#include "fat_read.h"

fat_status_t app_fat_create_file_zero(const char* path);
fat_status_t app_fat_delete_file_zero(const char* path);
fat_status_t app_fat_rename_file(const char* old_path, const char* new_filename);
fat_status_t app_fat_set_attributes(const char* path, unsigned char set_mask, unsigned char clear_mask);
fat_status_t app_fat_write_file_replace(const char* path, const unsigned char* data, unsigned int length);
fat_status_t app_fat_write_file_source(const char*,fat_file_source_fn,void*,unsigned int);
fat_status_t app_fat_append_file(const char* path, const unsigned char* data, unsigned int length);
/* Optional FAT_FILE_STREAM unit: existing file, <=65535 bytes, no sparse holes.
 * Keeps prefix/suffix; can extend at EOF. Cancel callback must not reenter FAT. */
fat_status_t app_fat_write_file_at(const char* path, unsigned int offset,
    const unsigned char* data, unsigned int length, fat_cancel_fn cancel);
fat_status_t app_fat_copy_file_new(const char* src_path, const char* dst_path);
fat_status_t app_fat_copy_file(const char* src_path, const char* dst_path,
    unsigned char replace, fat_cancel_fn cancel);
fat_status_t app_fat_mkdir(const char* path);
fat_status_t app_fat_rmdir(const char* path);
fat_status_t app_fat_set_volume_label(const char* label);

#endif
