#ifndef FAT_READ_H
#define FAT_READ_H

#define FAT_MAX_FILENAME 13
#define FAT_MAX_FILES 64

#define FAT_ATTR_READ_ONLY 0x01
#define FAT_ATTR_HIDDEN    0x02
#define FAT_ATTR_SYSTEM    0x04
#define FAT_ATTR_VOLUME    0x08
#define FAT_ATTR_DIRECTORY 0x10
#define FAT_ATTR_ARCHIVE   0x20

typedef struct {
    char filename[FAT_MAX_FILENAME];
    unsigned long file_size;
    unsigned int start_cluster;
    unsigned int write_time;
    unsigned int write_date;
    unsigned char attributes;
    unsigned char is_dir;
    unsigned char is_valid;
} fat_dirent_t;

typedef struct {
    unsigned char valid;
    unsigned int bytes_per_sector;
    unsigned char sectors_per_cluster;
    unsigned int reserved_sectors;
    unsigned char num_fats;
    unsigned int root_entries;
    unsigned int sectors_per_fat;
    unsigned int cluster_count;
    unsigned int root_sector;
    unsigned int data_sector;
} fat_params_t;

typedef struct {
    unsigned char valid;
    unsigned char fat_bits;
    unsigned char sectors_per_cluster;
    unsigned char num_fats;
    unsigned char high_capacity;
    unsigned int bytes_per_sector;
    unsigned int reserved_sectors;
    unsigned int root_entries;
    unsigned int sectors_per_fat;
    unsigned int cluster_count;
    unsigned int free_clusters;
    unsigned int volume_lba;
    unsigned int root_sector;
    unsigned int data_sector;
} fat_media_info_t;

typedef enum {
    FAT_OK = 0,
    FAT_ERR_MEDIA,
    FAT_ERR_FORMAT,
    FAT_ERR_NOTFOUND,
    FAT_ERR_READ,
    FAT_ERR_DENIED,
    FAT_ERR_EXISTS,
    FAT_ERR_NOTEMPTY,
    FAT_ERR_CANCELLED
} fat_status_t;

#if defined(DEBUGOUTPUT)
typedef struct {
    unsigned char valid;
    unsigned char source;
    unsigned char partition_type;
    unsigned char sectors_per_cluster;
    unsigned char num_fats;
    unsigned int partition_lba;
    unsigned int reserved_sectors;
    unsigned int sectors_per_fat;
    unsigned int root_entries;
    unsigned int root_sector;
    unsigned int data_sector;
    fat_status_t last_status;
} fat_diag_t;
#endif

fat_status_t fat_init(void);
/* Root/single-directory compatibility lookups link fat_legacy_lookup.c.
 * Normal OS/app paths use fat_find_path instead. */
fat_status_t fat_find_file(const char* filename, fat_dirent_t* entry);
fat_status_t fat_find_path(const char* path, fat_dirent_t* entry);
fat_status_t fat_find_file_in_dir(const char* dirname, const char* filename, fat_dirent_t* entry);
fat_status_t fat_read_file_bytes(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read);
/* Optional sequential reader (system/FAT_READ_CURSOR builds). Zero a separate
 * cursor for each opened entry. Backward reads restart safely; the ordinary
 * stateless reader and its entry metadata retain their existing contract. */
typedef struct { unsigned int cluster;unsigned long offset; } fat_read_cursor_t;
fat_status_t fat_read_file_bytes_cursor(fat_dirent_t* entry,unsigned long offset,unsigned char* buffer,unsigned int max_bytes,unsigned int* bytes_read,fat_read_cursor_t* cursor);
#if defined(JRE8BOS_ROM)
fat_status_t fat_build_sector_list(fat_dirent_t* entry, unsigned int* sectors, unsigned int max_sectors, unsigned int* sector_count);
#endif
fat_status_t fat_get_volume_label(char* label, unsigned int max_len);
fat_status_t fat_set_volume_label(const char* label);
fat_status_t fat_get_media_info(fat_media_info_t* info);
void fat_invalidate_media_info_cache(void);
fat_status_t fat_create_file_zero(const char* filename);
fat_status_t fat_create_file_zero_path(const char* path);
fat_status_t fat_write_file_new_path(const char* path, const unsigned char* data, unsigned int length);
fat_status_t fat_write_file_replace_path(const char* path, const unsigned char* data, unsigned int length);
/* App-linked FAT_FILE_STREAM profile: exact-length, non-reentrant source read.
 * The callback must not reenter this app-local FAT state. An independent
 * resident reader may supply bytes. Data is requested in <=512 bytes. */
typedef fat_status_t (*fat_file_source_fn)(void*,unsigned int,unsigned char*,unsigned int);
/* Create-only streaming counterpart; select FAT_FILE_STREAM_NEW. */
fat_status_t fat_write_file_new_source_path(const char*,fat_file_source_fn,void*,unsigned int);
fat_status_t fat_write_file_replace_source_path(const char*,fat_file_source_fn,void*,unsigned int);
fat_status_t fat_append_file_path(const char* path, const unsigned char* data, unsigned int length);
fat_status_t fat_copy_stream_new_path(const char* dst_path, unsigned char handle);
/* App-linked synchronous copy. Cancellation is polled before each read and
 * before directory publication. Callback must not reenter FAT. Replacement
 * keeps the original chain until publication; src_path identifies aliases. */
typedef unsigned char (*fat_cancel_fn)(void);
fat_status_t fat_copy_stream_path(const char* src_path, const char* dst_path,
    unsigned char handle, unsigned char replace, fat_cancel_fn cancel);
fat_status_t fat_delete_file_zero_path(const char* path);
fat_status_t fat_rename_path(const char* old_path, const char* new_filename);
fat_status_t fat_set_attributes_path(const char* path, unsigned char set_mask, unsigned char clear_mask);
fat_status_t fat_mkdir_path(const char* path);
fat_status_t fat_rmdir_path(const char* path);
fat_status_t fat_dir_open(const char* dirname);
fat_status_t fat_dir_open_root(void);
fat_status_t fat_dir_read_next(fat_dirent_t* entry, unsigned char* found);
#if defined(DEBUGOUTPUT)
void fat_get_diag(fat_diag_t* diag);
#endif

#endif
