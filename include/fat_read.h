#ifndef FAT_READ_H
#define FAT_READ_H

#define FAT_MAX_FILENAME 12
#define FAT_MAX_FILES 64

typedef struct {
    char filename[FAT_MAX_FILENAME];
    unsigned int file_size;
    unsigned int start_cluster;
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
    unsigned int root_sector;
    unsigned int data_sector;
} fat_params_t;

typedef enum {
    FAT_OK = 0,
    FAT_ERR_MEDIA,
    FAT_ERR_FORMAT,
    FAT_ERR_NOTFOUND,
    FAT_ERR_READ
} fat_status_t;

fat_status_t fat_init(void);
fat_status_t fat_find_file(const char* filename, fat_dirent_t* entry);
fat_status_t fat_read_file(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int* bytes_read);
fat_status_t fat_list_files(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count);

#endif
