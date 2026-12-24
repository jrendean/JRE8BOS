#ifndef FAT_INTERNAL_H
#define FAT_INTERNAL_H

#include "fat_read.h"
#include "block_device.h"
#include "fat_timestamp.h"

#if defined(FAT_MUTATION_ONLY) || defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_ROM)
/* Mount finishes decoding the BPB before any FAT/directory/file I/O. These
 * profiles do not link fat_media's later boot-label fallback, so the sector
 * has no retained contents. Ordinary media/label utilities keep their copy.
 * Reuse the low work sector rather than a second allocation or mapped RAM. */
#define boot_sector fat_buffer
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
#if defined(JRE8BOS_SYSTEM)
#include "sys_util.h"
/* The resident already exports the identical ASCII-only mapping. ROM and
 * standalone FAT apps keep their optional local implementation. */
#define fat_upper_char sys_ascii_upper_char
#else
char fat_upper_char(char c);
#endif
unsigned char fat_is_valid_name_char(char c);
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
