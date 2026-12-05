#ifndef FAT_INTERNAL_H
#define FAT_INTERNAL_H

#include "fat_read.h"
#include "block_device.h"
#include "fat_timestamp.h"

#if defined(FAT_MUTATION_ONLY)
/* Mount has finished before mutation data becomes live; this profile has no
 * file reader/iterator retaining a second work sector across the mount. */
#define boot_sector fat_buffer
#elif defined(JRE8BOS_SYSTEM) && defined(_Z80)
#define boot_sector ((unsigned char*)0x4000)
#else
extern unsigned char boot_sector[512];
#endif
extern unsigned char fat_buffer[512];
extern fat_params_t fat_params;
extern block_device_status_t fat_work_status;
extern unsigned int fat_volume_lba;

fat_status_t fat_status_from_block_status(block_device_status_t status);
unsigned int read_u16_le(const unsigned char* buf);
unsigned long read_u32_le(const unsigned char* buf);
unsigned char is_lfn_entry(unsigned char attr);
unsigned char is_valid_dirent(unsigned char attr);
unsigned char is_deleted(unsigned char first_char);
char fat_upper_char(char c);
unsigned char fat_name_equals(const char* a, const char* b);
const char* fat_path_separator(const char* path);
unsigned char fat_copy_path_part(char* dst, unsigned int max_len, const char* start, const char* end);
void fat_fill_dirent(const unsigned char* dir_entry_ptr, fat_dirent_t* entry);
void fat_8_3_to_str(const unsigned char* entry, char* name);
unsigned char fat_cluster_is_eof(unsigned int cluster);
fat_status_t fat_next_cluster(unsigned int cluster, unsigned int* next_cluster);
fat_status_t fat_find_in_location(unsigned char is_root,
                                  unsigned int dir_cluster,
                                  const char* filename,
                                  fat_dirent_t* entry,
                                  unsigned int* entry_lba,
                                  unsigned int* entry_offset);
fat_status_t fat_resolve_parent(const char* path,
                                unsigned char* parent_is_root,
                                unsigned int* parent_cluster,
                                char* filename,
                                unsigned int filename_len);
fat_status_t fat_add_entry_to_location(unsigned char is_root,
                                       unsigned int dir_cluster,
                                       const unsigned char* raw_name,
                                       unsigned char attributes,
                                       unsigned int start_cluster,
                                       unsigned long file_size);
fat_status_t fat_write_data_to_new_chain(const unsigned char* data,
                                         unsigned int length,
                                         unsigned int* first_cluster);
fat_status_t fat_find_entry_location_path(const char* path,
                                          fat_dirent_t* entry,
                                          unsigned int* entry_lba,
                                          unsigned int* entry_offset);
fat_status_t fat_update_file_entry(unsigned int entry_lba,
                                   unsigned int entry_offset,
                                   unsigned int start_cluster,
                                   unsigned long file_size);
void fat_write_u16_le(unsigned char* buf, unsigned int value);
void fat_write_u32_le(unsigned char* buf, unsigned long value);
unsigned char fat_format_8_3_name(const char* filename, unsigned char* out);
unsigned char fat_raw_name_equals(const unsigned char* entry, const unsigned char* raw_name);
void fat_fill_raw_entry(unsigned char* dir_entry_ptr,
                        const unsigned char* raw_name,
                        unsigned char attributes,
                        unsigned int start_cluster,
                        unsigned long file_size);
fat_status_t fat_set_cluster_value(unsigned int cluster, unsigned int value);
fat_status_t fat_find_free_cluster(unsigned int* cluster);
fat_status_t fat_free_cluster_chain(unsigned int cluster);
/* Reload/verify a previously located short-name slot into fat_buffer. */
fat_status_t fat_reload_entry(unsigned int lba, unsigned int offset,
                               const unsigned char* raw_name);

#endif
