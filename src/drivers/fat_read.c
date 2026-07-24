#include "fat_read.h"
#include "block_device.h"
#include <string.h>

#if defined(_6502) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#pragma bss-name(push, "HIGHBSS")
#endif

static unsigned char boot_sector[512];
static unsigned char fat_buffer[512];
static fat_params_t fat_params;
static unsigned int fat_work_dir_sector;
static unsigned int fat_work_dir_entries_per_sector;
static unsigned int fat_work_entry_idx;
static unsigned int fat_work_root_sectors;
static unsigned char* fat_work_dir_entry_ptr;
static block_device_status_t fat_work_status;
static unsigned int fat_volume_lba;
static unsigned int fat_dir_cursor_sector;
static unsigned int fat_dir_cursor_entry;
static unsigned int fat_dir_cursor_root_sectors;
static unsigned int fat_dir_cursor_cluster;
static unsigned int fat_dir_cursor_sector_in_cluster;
static unsigned char fat_dir_cursor_is_root;
static unsigned char fat_dir_cursor_valid;
#if defined(_FATDIAG)
static fat_diag_t fat_diag;
#endif

#if defined(_6502) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#pragma bss-name(pop)
#endif

#define FAT_MAX_DATA_CLUSTERS 0xFFF5U

static unsigned char fat_cluster_is_eof(unsigned int cluster);
static fat_status_t fat_next_cluster(unsigned int cluster, unsigned int* next_cluster);
static fat_status_t fat_set_cluster_value(unsigned int cluster, unsigned int value);
static fat_status_t fat_find_free_cluster(unsigned int* cluster);
static fat_status_t fat_count_free_clusters(unsigned int* free_clusters);
static fat_status_t fat_free_cluster_chain(unsigned int cluster);
static char fat_upper_char(char c);
static fat_status_t fat_create_file_zero_in_dir(const char* dirname, const char* filename);
static fat_status_t fat_create_file_entry_at_lba(unsigned int lba,
                                                 unsigned int sector_count,
                                                 const unsigned char* raw_name,
                                                 unsigned char attributes,
                                                 unsigned int start_cluster,
                                                 unsigned long file_size);
static fat_status_t fat_mkdir(const char* dirname);
static fat_status_t fat_mkdir_at_lba(unsigned int lba,
                                     unsigned int sector_count,
                                     unsigned int parent_cluster,
                                     const unsigned char* raw_name);
static fat_status_t fat_init_directory_cluster(unsigned int cluster, unsigned int parent_cluster);
static fat_status_t fat_rmdir(const char* dirname);
static fat_status_t fat_rmdir_at_lba(unsigned int lba,
                                     unsigned int sector_count,
                                     const unsigned char* raw_name);
static fat_status_t fat_dir_is_empty(unsigned int cluster);
static fat_status_t fat_write_file_new(const char* filename, const unsigned char* data, unsigned int length);
static fat_status_t fat_write_file_new_in_dir(const char* dirname, const char* filename, const unsigned char* data, unsigned int length);
static fat_status_t fat_write_file_new_at_lba(unsigned int lba,
                                              unsigned int sector_count,
                                              const unsigned char* raw_name,
                                              const unsigned char* data,
                                              unsigned int length);
static fat_status_t fat_delete_file_zero(const char* filename);
static fat_status_t fat_delete_file_zero_in_dir(const char* dirname, const char* filename);
static fat_status_t fat_delete_file_zero_at_lba(unsigned int lba,
                                                unsigned int sector_count,
                                                const unsigned char* raw_name);
static fat_status_t fat_rename_in_dir(const char* dirname, const char* old_filename, const char* new_filename);
static fat_status_t fat_rename_at_lba(unsigned int lba,
                                      unsigned int sector_count,
                                      const unsigned char* old_raw_name,
                                      const unsigned char* new_raw_name);

#if defined(_FATDIAG)
void fat_get_diag(fat_diag_t* diag) {
    if (diag == 0) {
        return;
    }

    memcpy(diag, &fat_diag, sizeof(fat_diag_t));
}
#endif

static fat_status_t fat_status_from_block_status(block_device_status_t status) {
    switch (status) {
        case BD_OK:
            return FAT_OK;
        case BD_ERR_MEDIA:
            return FAT_ERR_MEDIA;
        case BD_ERR_TIMEOUT:
            return FAT_ERR_READ;
        case BD_ERR_IO:
        default:
            return FAT_ERR_READ;
    }
}

static unsigned int read_u16_le(const unsigned char* buf) {
    return (unsigned int)buf[0] | ((unsigned int)buf[1] << 8);
}

static unsigned long read_u32_le(const unsigned char* buf) {
    return (unsigned long)buf[0] |
           ((unsigned long)buf[1] << 8) |
           ((unsigned long)buf[2] << 16) |
           ((unsigned long)buf[3] << 24);
}

static void write_u16_le(unsigned char* buf, unsigned int value) {
    buf[0] = (unsigned char)value;
    buf[1] = (unsigned char)(value >> 8);
}

static void write_u32_le(unsigned char* buf, unsigned long value) {
    buf[0] = (unsigned char)value;
    buf[1] = (unsigned char)(value >> 8);
    buf[2] = (unsigned char)(value >> 16);
    buf[3] = (unsigned char)(value >> 24);
}

static int is_lfn_entry(unsigned char attr) {
    return (attr & 0x0F) == 0x0F;
}

static int is_valid_dirent(unsigned char attr) {
    return (attr & 0x08) == 0 && (attr & 0x80) == 0;
}

static int is_deleted(unsigned char first_char) {
    return first_char == 0xE5;
}

static void fat_copy_label_field(const unsigned char* src, char* dst, unsigned int max_len) {
    unsigned int end;
    unsigned int i;

    if (max_len == 0) {
        return;
    }

    end = 11;
    while (end > 0 && src[end - 1] == 0x20) {
        end--;
    }

    if (end >= max_len) {
        end = max_len - 1;
    }

    for (i = 0; i < end; i++) {
        dst[i] = (char)src[i];
    }
    dst[end] = '\0';
}

static unsigned char fat_label_field_has_text(const unsigned char* src) {
    unsigned int i;

    for (i = 0; i < 11; i++) {
        if (src[i] != 0x20 && src[i] != 0x00) {
            return 1;
        }
    }

    return 0;
}

static void fat_8_3_to_str(const unsigned char* entry, char* name) {
    unsigned int i, j;
    unsigned char c;

    j = 0;
    for (i = 0; i < 8; i++) {
        c = entry[i];
        if (c == 0x20) {
            break;
        }
        if (j < FAT_MAX_FILENAME - 1) {
            name[j++] = c;
        }
    }

    if (entry[8] != 0x20) {
        if (j < FAT_MAX_FILENAME - 1) {
            name[j++] = '.';
        }
        for (i = 0; i < 3; i++) {
            c = entry[8 + i];
            if (c == 0x20) {
                break;
            }
            if (j < FAT_MAX_FILENAME - 1) {
                name[j++] = c;
            }
        }
    }

    name[j] = '\0';
}

static unsigned char fat_is_valid_name_char(char c) {
    if (c >= 'A' && c <= 'Z') {
        return 1;
    }
    if (c >= 'a' && c <= 'z') {
        return 1;
    }
    if (c >= '0' && c <= '9') {
        return 1;
    }
    switch (c) {
        case '$':
        case '%':
        case '\'':
        case '-':
        case '_':
        case '@':
        case '~':
        case '`':
        case '!':
        case '(':
        case ')':
        case '{':
        case '}':
        case '^':
        case '#':
        case '&':
            return 1;
    }

    return 0;
}

static unsigned char fat_format_8_3_name(const char* filename, unsigned char* out) {
    unsigned int i;
    unsigned int name_len = 0;
    unsigned int ext_len = 0;
    unsigned char in_ext = 0;
    char c;

    for (i = 0; i < 11; i++) {
        out[i] = ' ';
    }
    if (filename == 0 || filename[0] == '\0' || filename[0] == '.') {
        return 0;
    }

    while (*filename != '\0') {
        c = *filename++;
        if (c == '/' || c == '\\' || c == ':') {
            return 0;
        }
        if (c == '.') {
            if (in_ext || name_len == 0) {
                return 0;
            }
            in_ext = 1;
            continue;
        }
        if (!fat_is_valid_name_char(c)) {
            return 0;
        }
        c = fat_upper_char(c);
        if (!in_ext) {
            if (name_len >= 8) {
                return 0;
            }
            out[name_len++] = (unsigned char)c;
        } else {
            if (ext_len >= 3) {
                return 0;
            }
            out[8 + ext_len++] = (unsigned char)c;
        }
    }

    return (unsigned char)(name_len != 0);
}

static char fat_upper_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }

    return c;
}

static unsigned char fat_name_equals(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (fat_upper_char(*a) != fat_upper_char(*b)) {
            return 0;
        }
        a++;
        b++;
    }

    return (unsigned char)(*a == '\0' && *b == '\0');
}

static unsigned char fat_raw_name_equals(const unsigned char* entry, const unsigned char* raw_name) {
    unsigned int i;

    for (i = 0; i < 11; i++) {
        if (entry[i] != raw_name[i]) {
            return 0;
        }
    }

    return 1;
}

static void fat_fill_raw_entry(unsigned char* dir_entry_ptr,
                               const unsigned char* raw_name,
                               unsigned char attributes,
                               unsigned int start_cluster,
                               unsigned long file_size) {
    unsigned int i;

    for (i = 0; i < 32; i++) {
        dir_entry_ptr[i] = 0;
    }
    for (i = 0; i < 11; i++) {
        dir_entry_ptr[i] = raw_name[i];
    }
    dir_entry_ptr[11] = attributes;
    write_u16_le(&dir_entry_ptr[26], start_cluster);
    write_u32_le(&dir_entry_ptr[28], file_size);
}

static const char* fat_path_separator(const char* path) {
    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            return path;
        }
        path++;
    }

    return 0;
}

static unsigned char fat_copy_path_part(char* dst, unsigned int max_len, const char* start, const char* end) {
    unsigned int len = 0;

    while (start != end && *start != '\0') {
        if (len >= max_len - 1) {
            return 0;
        }
        dst[len++] = *start++;
    }

    if (len == 0) {
        return 0;
    }

    dst[len] = '\0';
    return 1;
}

static unsigned char fat_bpb_is_supported(const unsigned char* sector) {
    unsigned int bytes_per_sector = read_u16_le(&sector[11]);
    unsigned char sectors_per_cluster = sector[13];
    unsigned int reserved_sectors = read_u16_le(&sector[14]);
    unsigned char num_fats = sector[16];
    unsigned int sectors_per_fat = read_u16_le(&sector[22]);
    unsigned int root_entries = read_u16_le(&sector[17]);

    if (bytes_per_sector != 512) {
        return 0;
    }
    if (sectors_per_cluster == 0) {
        return 0;
    }
    if (reserved_sectors == 0 || num_fats == 0) {
        return 0;
    }
    if (root_entries == 0 || sectors_per_fat == 0) {
        return 0;
    }

    return 1;
}

static void fat_fill_dirent(const unsigned char* dir_entry_ptr, fat_dirent_t* entry) {
    fat_8_3_to_str(dir_entry_ptr, entry->filename);
    entry->file_size = read_u32_le(&dir_entry_ptr[28]);
    entry->start_cluster = read_u16_le(&dir_entry_ptr[26]);
    entry->attributes = dir_entry_ptr[11];
    entry->is_dir = (entry->attributes & FAT_ATTR_DIRECTORY) != 0;
    entry->is_valid = 1;
}

fat_status_t fat_init(void) {
    unsigned char partition_idx;
    unsigned char found_partition = 0;
    unsigned int cluster_count;
    unsigned int addressable_clusters;
#if defined(_FATDIAG)
    memset(&fat_diag, 0, sizeof(fat_diag_t));
    fat_diag.last_status = FAT_ERR_FORMAT;
#endif

    fat_params.valid = 0;
    fat_volume_lba = 0;

    fat_work_status = block_device_read(0, boot_sector);
    if (fat_work_status != BD_OK) {
#if defined(_FATDIAG)
        fat_diag.last_status = fat_status_from_block_status(fat_work_status);
#endif
        return fat_status_from_block_status(fat_work_status);
    }

    if (boot_sector[510] != 0x55 || boot_sector[511] != 0xAA) {
#if defined(_FATDIAG)
        fat_diag.last_status = FAT_ERR_FORMAT;
#endif
        return FAT_ERR_FORMAT;
    }

#if defined(_FATDIAG)
    fat_diag.source = 1;
#endif

    if (!fat_bpb_is_supported(boot_sector)) {
        for (partition_idx = 0; partition_idx < 4; partition_idx++) {
            unsigned int part_entry = 446U + ((unsigned int)partition_idx * 16U);
            unsigned char partition_type = boot_sector[part_entry + 4];
            unsigned long partition_lba = read_u32_le(&boot_sector[part_entry + 8]);

            if ((partition_type != 0x01 && partition_type != 0x04 &&
                 partition_type != 0x06 && partition_type != 0x0E) ||
                partition_lba == 0 || partition_lba > 0xFFFFUL) {
                continue;
            }

#if defined(_FATDIAG)
            fat_diag.partition_type = partition_type;
            fat_diag.partition_lba = (unsigned int)partition_lba;
#endif

            fat_work_status = block_device_read((unsigned int)partition_lba, boot_sector);
            if (fat_work_status != BD_OK) {
#if defined(_FATDIAG)
                fat_diag.last_status = fat_status_from_block_status(fat_work_status);
#endif
                return fat_status_from_block_status(fat_work_status);
            }

            if (boot_sector[510] != 0x55 || boot_sector[511] != 0xAA) {
                continue;
            }

            if (!fat_bpb_is_supported(boot_sector)) {
                continue;
            }

            fat_volume_lba = (unsigned int)partition_lba;
#if defined(_FATDIAG)
            fat_diag.source = 2;
#endif
            found_partition = 1;
            break;
        }

        if (!found_partition) {
#if defined(_FATDIAG)
            fat_diag.last_status = FAT_ERR_FORMAT;
#endif
            return FAT_ERR_FORMAT;
        }
    }

    fat_params.bytes_per_sector = read_u16_le(&boot_sector[11]);
    fat_params.sectors_per_cluster = boot_sector[13];
    fat_params.reserved_sectors = read_u16_le(&boot_sector[14]);
    fat_params.num_fats = boot_sector[16];
    fat_params.root_entries = read_u16_le(&boot_sector[17]);
    fat_params.sectors_per_fat = read_u16_le(&boot_sector[22]);

    if (!fat_bpb_is_supported(boot_sector)) {
#if defined(_FATDIAG)
        fat_diag.last_status = FAT_ERR_FORMAT;
#endif
        return FAT_ERR_FORMAT;
    }

    fat_params.root_sector = fat_volume_lba + fat_params.reserved_sectors + 
                             (fat_params.num_fats * fat_params.sectors_per_fat);
    
    fat_params.data_sector = fat_params.root_sector + 
                             ((fat_params.root_entries * 32 + 511) / 512);

    if (fat_params.data_sector >= 0xFFFFU) {
#if defined(_FATDIAG)
        fat_diag.last_status = FAT_ERR_FORMAT;
#endif
        return FAT_ERR_FORMAT;
    }
    if (fat_params.sectors_per_fat > 255) {
        cluster_count = FAT_MAX_DATA_CLUSTERS;
    } else {
        cluster_count = (fat_params.sectors_per_fat * 256U) - 2U;
    }
    addressable_clusters = (0xFFFFU - fat_params.data_sector) / fat_params.sectors_per_cluster;
    if (cluster_count > addressable_clusters) {
        cluster_count = addressable_clusters;
    }
    fat_params.cluster_count = cluster_count;
    if (fat_params.cluster_count == 0) {
#if defined(_FATDIAG)
        fat_diag.last_status = FAT_ERR_FORMAT;
#endif
        return FAT_ERR_FORMAT;
    }

#if defined(_FATDIAG)
    fat_diag.valid = 1;
    fat_diag.partition_lba = fat_volume_lba;
    fat_diag.sectors_per_cluster = fat_params.sectors_per_cluster;
    fat_diag.num_fats = fat_params.num_fats;
    fat_diag.reserved_sectors = fat_params.reserved_sectors;
    fat_diag.sectors_per_fat = fat_params.sectors_per_fat;
    fat_diag.root_entries = fat_params.root_entries;
    fat_diag.root_sector = fat_params.root_sector;
    fat_diag.data_sector = fat_params.data_sector;
    fat_diag.last_status = FAT_OK;
#endif

    fat_params.valid = 1;
    return FAT_OK;
}

fat_status_t fat_find_file(const char* filename, fat_dirent_t* entry) {
    unsigned int dir_sector;
    unsigned int dir_entries_per_sector;
    unsigned int entry_idx;
    unsigned int root_sectors;
    unsigned char* dir_entry_ptr;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }

    entry->is_valid = 0;
    dir_entries_per_sector = 512 / 32;
    root_sectors = (fat_params.root_entries * 32 + 511) / 512;

    for (dir_sector = 0; dir_sector < root_sectors; dir_sector++) {
        fat_work_status = block_device_read(fat_params.root_sector + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < dir_entries_per_sector; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx * 32];

            if (dir_entry_ptr[0] == 0x00) {
                break;
            }

            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }

            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }

            fat_8_3_to_str(dir_entry_ptr, entry->filename);

            if (fat_name_equals(entry->filename, filename)) {
                fat_fill_dirent(dir_entry_ptr, entry);
                return FAT_OK;
            }
        }
    }

    return FAT_ERR_NOTFOUND;
}

fat_status_t fat_find_path(const char* path, fat_dirent_t* entry) {
    const char* sep;
    char dirname[FAT_MAX_FILENAME];
    char filename[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_find_file(path, entry);
    }

    if (fat_path_separator(sep + 1) != 0) {
        return FAT_ERR_NOTFOUND;
    }

    if (!fat_copy_path_part(dirname, sizeof(dirname), path, sep) ||
        !fat_copy_path_part(filename, sizeof(filename), sep + 1, 0)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_find_file_in_dir(dirname, filename, entry);
}

fat_status_t fat_get_volume_label(char* label, unsigned int max_len) {
    if (!fat_params.valid || label == 0 || max_len == 0) {
        return FAT_ERR_FORMAT;
    }

    label[0] = '\0';
    fat_work_dir_entries_per_sector = 512 / 32;
    fat_work_root_sectors = (fat_params.root_entries * 32 + 511) / 512;

    for (fat_work_dir_sector = 0; fat_work_dir_sector < fat_work_root_sectors; fat_work_dir_sector++) {
        fat_work_status = block_device_read(fat_params.root_sector + fat_work_dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (fat_work_entry_idx = 0; fat_work_entry_idx < fat_work_dir_entries_per_sector; fat_work_entry_idx++) {
            fat_work_dir_entry_ptr = &fat_buffer[fat_work_entry_idx * 32];

            if (fat_work_dir_entry_ptr[0] == 0x00) {
                break;
            }

            if (is_deleted(fat_work_dir_entry_ptr[0]) || is_lfn_entry(fat_work_dir_entry_ptr[11])) {
                continue;
            }

            if ((fat_work_dir_entry_ptr[11] & 0x08) != 0 && (fat_work_dir_entry_ptr[11] & 0x10) == 0) {
                if (fat_label_field_has_text(fat_work_dir_entry_ptr)) {
                    fat_copy_label_field(fat_work_dir_entry_ptr, label, max_len);
                    return FAT_OK;
                }
            }
        }
    }

    if (fat_params.root_entries == 0) {
        if (fat_label_field_has_text(&boot_sector[71])) {
            fat_copy_label_field(&boot_sector[71], label, max_len);
            return FAT_OK;
        }
    } else {
        if (fat_label_field_has_text(&boot_sector[43])) {
            fat_copy_label_field(&boot_sector[43], label, max_len);
            return FAT_OK;
        }
    }

    return FAT_ERR_NOTFOUND;
}

fat_status_t fat_get_media_info(fat_media_info_t* info) {
    fat_status_t status;
    unsigned int free_clusters;

    if (!fat_params.valid || info == 0) {
        return FAT_ERR_FORMAT;
    }

    status = fat_count_free_clusters(&free_clusters);
    if (status != FAT_OK) {
        return status;
    }

    info->valid = fat_params.valid;
    info->fat_bits = 16;
    info->sectors_per_cluster = fat_params.sectors_per_cluster;
    info->num_fats = fat_params.num_fats;
    info->high_capacity = block_device_is_high_capacity();
    info->bytes_per_sector = fat_params.bytes_per_sector;
    info->reserved_sectors = fat_params.reserved_sectors;
    info->root_entries = fat_params.root_entries;
    info->sectors_per_fat = fat_params.sectors_per_fat;
    info->cluster_count = fat_params.cluster_count;
    info->free_clusters = free_clusters;
    info->volume_lba = fat_volume_lba;
    info->root_sector = fat_params.root_sector;
    info->data_sector = fat_params.data_sector;

    return FAT_OK;
}

fat_status_t fat_create_file_zero(const char* filename) {
    fat_dirent_t existing;
    fat_status_t status;
    unsigned char raw_name[11];
    unsigned int root_sectors;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_file(filename, &existing);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }

    root_sectors = (fat_params.root_entries * 32 + 511) / 512;
    return fat_create_file_entry_at_lba(fat_params.root_sector, root_sectors, raw_name, FAT_ATTR_ARCHIVE, 0, 0);
}

fat_status_t fat_create_file_zero_path(const char* path) {
    const char* sep;
    char dirname[FAT_MAX_FILENAME];
    char filename[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_create_file_zero(path);
    }

    if (fat_path_separator(sep + 1) != 0) {
        return FAT_ERR_NOTFOUND;
    }

    if (!fat_copy_path_part(dirname, sizeof(dirname), path, sep) ||
        !fat_copy_path_part(filename, sizeof(filename), sep + 1, 0)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_create_file_zero_in_dir(dirname, filename);
}

static fat_status_t fat_create_file_zero_in_dir(const char* dirname, const char* filename) {
    fat_dirent_t dir_entry;
    fat_dirent_t existing;
    fat_status_t status;
    unsigned char raw_name[11];
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_file(dirname, &dir_entry);
    if (status != FAT_OK) {
        return status;
    }
    if (!dir_entry.is_dir || dir_entry.start_cluster < 2) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_file_in_dir(dirname, filename, &existing);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }

    cluster = dir_entry.start_cluster;
    while (!fat_cluster_is_eof(cluster)) {
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            status = fat_create_file_entry_at_lba(cluster_sector + sector_idx, 1, raw_name, FAT_ATTR_ARCHIVE, 0, 0);
            if (status == FAT_OK || status != FAT_ERR_FORMAT) {
                return status;
            }
        }

        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    return FAT_ERR_FORMAT;
}

static fat_status_t fat_create_file_entry_at_lba(unsigned int lba,
                                                 unsigned int sector_count,
                                                 const unsigned char* raw_name,
                                                 unsigned char attributes,
                                                 unsigned int start_cluster,
                                                 unsigned long file_size) {
    unsigned int dir_sector;
    unsigned int entry_idx;
    unsigned char* dir_entry_ptr;

    for (dir_sector = 0; dir_sector < sector_count; dir_sector++) {
        fat_work_status = block_device_read(lba + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx * 32];
            if (dir_entry_ptr[0] != 0x00 && !is_deleted(dir_entry_ptr[0])) {
                continue;
            }

            fat_fill_raw_entry(dir_entry_ptr, raw_name, attributes, start_cluster, file_size);

            fat_work_status = block_device_write(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            return FAT_OK;
        }
    }

    return FAT_ERR_FORMAT;
}

fat_status_t fat_write_file_new_path(const char* path, const unsigned char* data, unsigned int length) {
    const char* sep;
    char dirname[FAT_MAX_FILENAME];
    char filename[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0' || data == 0 || length == 0) {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_write_file_new(path, data, length);
    }

    if (fat_path_separator(sep + 1) != 0) {
        return FAT_ERR_NOTFOUND;
    }

    if (!fat_copy_path_part(dirname, sizeof(dirname), path, sep) ||
        !fat_copy_path_part(filename, sizeof(filename), sep + 1, 0)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_write_file_new_in_dir(dirname, filename, data, length);
}

static fat_status_t fat_write_file_new(const char* filename, const unsigned char* data, unsigned int length) {
    fat_dirent_t existing;
    fat_status_t status;
    unsigned char raw_name[11];
    unsigned int root_sectors;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_file(filename, &existing);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }

    root_sectors = (fat_params.root_entries * 32 + 511) / 512;
    return fat_write_file_new_at_lba(fat_params.root_sector, root_sectors, raw_name, data, length);
}

static fat_status_t fat_write_file_new_in_dir(const char* dirname, const char* filename, const unsigned char* data, unsigned int length) {
    fat_dirent_t dir_entry;
    fat_dirent_t existing;
    fat_status_t status;
    unsigned char raw_name[11];
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_file(dirname, &dir_entry);
    if (status != FAT_OK) {
        return status;
    }
    if (!dir_entry.is_dir || dir_entry.start_cluster < 2) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_file_in_dir(dirname, filename, &existing);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }

    cluster = dir_entry.start_cluster;
    while (!fat_cluster_is_eof(cluster)) {
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            status = fat_write_file_new_at_lba(cluster_sector + sector_idx, 1, raw_name, data, length);
            if (status == FAT_OK || status != FAT_ERR_FORMAT) {
                return status;
            }
        }

        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    return FAT_ERR_FORMAT;
}

static fat_status_t fat_write_file_new_at_lba(unsigned int lba,
                                              unsigned int sector_count,
                                              const unsigned char* raw_name,
                                              const unsigned char* data,
                                              unsigned int length) {
    fat_status_t status;
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int data_idx;
    unsigned int copy_count;
    unsigned int i;

    if ((unsigned long)length > (unsigned long)fat_params.sectors_per_cluster * 512UL) {
        return FAT_ERR_FORMAT;
    }

    status = fat_find_free_cluster(&cluster);
    if (status != FAT_OK) {
        return status;
    }

    status = fat_set_cluster_value(cluster, 0xFFFF);
    if (status != FAT_OK) {
        return status;
    }

    cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
    data_idx = 0;
    for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
        for (i = 0; i < 512; i++) {
            fat_buffer[i] = 0;
        }

        copy_count = 0;
        if (data_idx < length) {
            copy_count = length - data_idx;
            if (copy_count > 512) {
                copy_count = 512;
            }
        }
        for (i = 0; i < copy_count; i++) {
            fat_buffer[i] = data[data_idx + i];
        }

        fat_work_status = block_device_write(cluster_sector + sector_idx, fat_buffer);
        if (fat_work_status != BD_OK) {
            fat_set_cluster_value(cluster, 0);
            return fat_status_from_block_status(fat_work_status);
        }
        data_idx += copy_count;
    }

    status = fat_create_file_entry_at_lba(lba, sector_count, raw_name, FAT_ATTR_ARCHIVE, cluster, length);
    if (status != FAT_OK) {
        fat_set_cluster_value(cluster, 0);
    }
    return status;
}

fat_status_t fat_mkdir_path(const char* path) {
    const char* sep;

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_mkdir(path);
    }

    return FAT_ERR_NOTFOUND;
}

static fat_status_t fat_mkdir(const char* dirname) {
    fat_dirent_t existing;
    fat_status_t status;
    unsigned char raw_name[11];
    unsigned int root_sectors;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(dirname, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_file(dirname, &existing);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }

    root_sectors = (fat_params.root_entries * 32 + 511) / 512;
    return fat_mkdir_at_lba(fat_params.root_sector, root_sectors, 0, raw_name);
}

static fat_status_t fat_mkdir_at_lba(unsigned int lba,
                                     unsigned int sector_count,
                                     unsigned int parent_cluster,
                                     const unsigned char* raw_name) {
    fat_status_t status;
    unsigned int cluster;

    status = fat_find_free_cluster(&cluster);
    if (status != FAT_OK) {
        return status;
    }

    status = fat_set_cluster_value(cluster, 0xFFFF);
    if (status != FAT_OK) {
        return status;
    }

    status = fat_init_directory_cluster(cluster, parent_cluster);
    if (status != FAT_OK) {
        fat_set_cluster_value(cluster, 0);
        return status;
    }

    status = fat_create_file_entry_at_lba(lba, sector_count, raw_name, FAT_ATTR_DIRECTORY, cluster, 0);
    if (status != FAT_OK) {
        fat_set_cluster_value(cluster, 0);
    }
    return status;
}

static fat_status_t fat_init_directory_cluster(unsigned int cluster, unsigned int parent_cluster) {
    static const unsigned char dot_name[11] = { '.', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ' };
    static const unsigned char dotdot_name[11] = { '.', '.', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ' };
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int i;

    cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
    for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
        for (i = 0; i < 512; i++) {
            fat_buffer[i] = 0;
        }
        if (sector_idx == 0) {
            fat_fill_raw_entry(&fat_buffer[0], dot_name, FAT_ATTR_DIRECTORY, cluster, 0);
            fat_fill_raw_entry(&fat_buffer[32], dotdot_name, FAT_ATTR_DIRECTORY, parent_cluster, 0);
        }
        fat_work_status = block_device_write(cluster_sector + sector_idx, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }
    }

    return FAT_OK;
}

fat_status_t fat_rmdir_path(const char* path) {
    const char* sep;

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_rmdir(path);
    }

    return FAT_ERR_NOTFOUND;
}

static fat_status_t fat_rmdir(const char* dirname) {
    unsigned char raw_name[11];
    unsigned int root_sectors;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(dirname, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    root_sectors = (fat_params.root_entries * 32 + 511) / 512;
    return fat_rmdir_at_lba(fat_params.root_sector, root_sectors, raw_name);
}

static fat_status_t fat_rmdir_at_lba(unsigned int lba,
                                     unsigned int sector_count,
                                     const unsigned char* raw_name) {
    unsigned int dir_sector;
    unsigned int entry_idx;
    unsigned char* dir_entry_ptr;
    unsigned char attributes;
    unsigned int start_cluster;
    fat_status_t status;

    for (dir_sector = 0; dir_sector < sector_count; dir_sector++) {
        fat_work_status = block_device_read(lba + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx * 32];

            if (dir_entry_ptr[0] == 0x00) {
                return FAT_ERR_NOTFOUND;
            }
            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }
            if (!fat_raw_name_equals(dir_entry_ptr, raw_name)) {
                continue;
            }

            attributes = dir_entry_ptr[11];
            if ((attributes & FAT_ATTR_DIRECTORY) == 0) {
                return FAT_ERR_NOTFOUND;
            }
            if ((attributes & (FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN | FAT_ATTR_SYSTEM)) != 0) {
                return FAT_ERR_DENIED;
            }

            start_cluster = read_u16_le(&dir_entry_ptr[26]);
            if (start_cluster < 2) {
                return FAT_ERR_FORMAT;
            }

            status = fat_dir_is_empty(start_cluster);
            if (status != FAT_OK) {
                return status;
            }

            fat_work_status = block_device_read(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            dir_entry_ptr = &fat_buffer[entry_idx * 32];
            if (!fat_raw_name_equals(dir_entry_ptr, raw_name)) {
                return FAT_ERR_NOTFOUND;
            }
            dir_entry_ptr[0] = 0xE5;
            fat_work_status = block_device_write(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            return fat_free_cluster_chain(start_cluster);
        }
    }

    return FAT_ERR_NOTFOUND;
}

static fat_status_t fat_dir_is_empty(unsigned int cluster) {
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int entry_idx;
    unsigned char* dir_entry_ptr;
    fat_status_t status;

    while (!fat_cluster_is_eof(cluster)) {
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            fat_work_status = block_device_read(cluster_sector + sector_idx, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }

            for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
                dir_entry_ptr = &fat_buffer[entry_idx * 32];
                if (dir_entry_ptr[0] == 0x00) {
                    return FAT_OK;
                }
                if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                    continue;
                }
                if (dir_entry_ptr[0] == '.' &&
                    (dir_entry_ptr[1] == ' ' || dir_entry_ptr[1] == '.')) {
                    continue;
                }
                return FAT_ERR_NOTEMPTY;
            }
        }

        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    return FAT_OK;
}

fat_status_t fat_delete_file_zero_path(const char* path) {
    const char* sep;
    char dirname[FAT_MAX_FILENAME];
    char filename[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_delete_file_zero(path);
    }

    if (fat_path_separator(sep + 1) != 0) {
        return FAT_ERR_NOTFOUND;
    }

    if (!fat_copy_path_part(dirname, sizeof(dirname), path, sep) ||
        !fat_copy_path_part(filename, sizeof(filename), sep + 1, 0)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_delete_file_zero_in_dir(dirname, filename);
}

static fat_status_t fat_delete_file_zero(const char* filename) {
    unsigned char raw_name[11];
    unsigned int root_sectors;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    root_sectors = (fat_params.root_entries * 32 + 511) / 512;
    return fat_delete_file_zero_at_lba(fat_params.root_sector, root_sectors, raw_name);
}

static fat_status_t fat_delete_file_zero_in_dir(const char* dirname, const char* filename) {
    fat_dirent_t dir_entry;
    fat_status_t status;
    unsigned char raw_name[11];
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_file(dirname, &dir_entry);
    if (status != FAT_OK) {
        return status;
    }
    if (!dir_entry.is_dir || dir_entry.start_cluster < 2) {
        return FAT_ERR_NOTFOUND;
    }

    cluster = dir_entry.start_cluster;
    while (!fat_cluster_is_eof(cluster)) {
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            status = fat_delete_file_zero_at_lba(cluster_sector + sector_idx, 1, raw_name);
            if (status != FAT_ERR_NOTFOUND) {
                return status;
            }
        }

        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    return FAT_ERR_NOTFOUND;
}

static fat_status_t fat_delete_file_zero_at_lba(unsigned int lba,
                                                unsigned int sector_count,
                                                const unsigned char* raw_name) {
    unsigned int dir_sector;
    unsigned int entry_idx;
    unsigned char* dir_entry_ptr;
    unsigned char attributes;
    unsigned int start_cluster;

    for (dir_sector = 0; dir_sector < sector_count; dir_sector++) {
        fat_work_status = block_device_read(lba + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx * 32];

            if (dir_entry_ptr[0] == 0x00) {
                return FAT_ERR_NOTFOUND;
            }
            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }
            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }
            if (!fat_raw_name_equals(dir_entry_ptr, raw_name)) {
                continue;
            }

            attributes = dir_entry_ptr[11];
            if ((attributes & (FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN |
                               FAT_ATTR_SYSTEM | FAT_ATTR_DIRECTORY)) != 0) {
                return FAT_ERR_DENIED;
            }
            start_cluster = read_u16_le(&dir_entry_ptr[26]);

            dir_entry_ptr[0] = 0xE5;
            fat_work_status = block_device_write(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            if (start_cluster >= 2) {
                return fat_free_cluster_chain(start_cluster);
            }
            return FAT_OK;
        }
    }

    return FAT_ERR_NOTFOUND;
}

fat_status_t fat_rename_path(const char* old_path, const char* new_filename) {
    const char* sep;
    char dirname[FAT_MAX_FILENAME];
    char old_filename[FAT_MAX_FILENAME];

    if (old_path == 0 || old_path[0] == '\0' ||
        new_filename == 0 || new_filename[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }
    if (fat_path_separator(new_filename) != 0) {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(old_path);
    if (sep == 0) {
        return fat_rename_in_dir(0, old_path, new_filename);
    }

    if (fat_path_separator(sep + 1) != 0) {
        return FAT_ERR_NOTFOUND;
    }

    if (!fat_copy_path_part(dirname, sizeof(dirname), old_path, sep) ||
        !fat_copy_path_part(old_filename, sizeof(old_filename), sep + 1, 0)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_rename_in_dir(dirname, old_filename, new_filename);
}

static fat_status_t fat_rename_in_dir(const char* dirname, const char* old_filename, const char* new_filename) {
    fat_dirent_t dir_entry;
    fat_dirent_t existing;
    fat_status_t status;
    unsigned char old_raw_name[11];
    unsigned char new_raw_name[11];
    unsigned int root_sectors;
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(old_filename, old_raw_name) ||
        !fat_format_8_3_name(new_filename, new_raw_name)) {
        return FAT_ERR_NOTFOUND;
    }
    if (fat_raw_name_equals(old_raw_name, new_raw_name)) {
        return FAT_OK;
    }

    if (dirname == 0 || dirname[0] == '\0') {
        status = fat_find_file(new_filename, &existing);
        if (status == FAT_OK) {
            return FAT_ERR_EXISTS;
        }
        if (status != FAT_ERR_NOTFOUND) {
            return status;
        }
        root_sectors = (fat_params.root_entries * 32 + 511) / 512;
        return fat_rename_at_lba(fat_params.root_sector, root_sectors, old_raw_name, new_raw_name);
    }

    status = fat_find_file(dirname, &dir_entry);
    if (status != FAT_OK) {
        return status;
    }
    if (!dir_entry.is_dir || dir_entry.start_cluster < 2) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_find_file_in_dir(dirname, new_filename, &existing);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }

    cluster = dir_entry.start_cluster;
    while (!fat_cluster_is_eof(cluster)) {
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            status = fat_rename_at_lba(cluster_sector + sector_idx, 1, old_raw_name, new_raw_name);
            if (status != FAT_ERR_NOTFOUND) {
                return status;
            }
        }

        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    return FAT_ERR_NOTFOUND;
}

static fat_status_t fat_rename_at_lba(unsigned int lba,
                                      unsigned int sector_count,
                                      const unsigned char* old_raw_name,
                                      const unsigned char* new_raw_name) {
    unsigned int dir_sector;
    unsigned int entry_idx;
    unsigned int i;
    unsigned char* dir_entry_ptr;
    unsigned char attributes;

    for (dir_sector = 0; dir_sector < sector_count; dir_sector++) {
        fat_work_status = block_device_read(lba + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx * 32];
            if (dir_entry_ptr[0] == 0x00) {
                return FAT_ERR_NOTFOUND;
            }
            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }
            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }
            if (!fat_raw_name_equals(dir_entry_ptr, old_raw_name)) {
                continue;
            }

            attributes = dir_entry_ptr[11];
            if ((attributes & (FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN |
                               FAT_ATTR_SYSTEM | FAT_ATTR_VOLUME)) != 0) {
                return FAT_ERR_DENIED;
            }
            for (i = 0; i < 11; i++) {
                dir_entry_ptr[i] = new_raw_name[i];
            }

            fat_work_status = block_device_write(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            return FAT_OK;
        }
    }

    return FAT_ERR_NOTFOUND;
}

fat_status_t fat_dir_open_root(void) {
    if (!fat_params.valid) {
        fat_dir_cursor_valid = 0;
        return FAT_ERR_FORMAT;
    }

    fat_dir_cursor_sector = 0;
    fat_dir_cursor_entry = 0;
    fat_dir_cursor_root_sectors = (fat_params.root_entries * 32 + 511) / 512;
    fat_dir_cursor_cluster = 0;
    fat_dir_cursor_sector_in_cluster = 0;
    fat_dir_cursor_is_root = 1;
    fat_dir_cursor_valid = 1;
    return FAT_OK;
}

fat_status_t fat_dir_open(const char* dirname) {
    fat_dirent_t dir_entry;
    fat_status_t status;

    if (dirname == 0 || dirname[0] == '\0') {
        return fat_dir_open_root();
    }

    status = fat_find_file(dirname, &dir_entry);
    if (status != FAT_OK) {
        fat_dir_cursor_valid = 0;
        return status;
    }
    if (!dir_entry.is_dir || dir_entry.start_cluster < 2) {
        fat_dir_cursor_valid = 0;
        return FAT_ERR_NOTFOUND;
    }

    fat_dir_cursor_sector = 0;
    fat_dir_cursor_entry = 0;
    fat_dir_cursor_root_sectors = 0;
    fat_dir_cursor_cluster = dir_entry.start_cluster;
    fat_dir_cursor_sector_in_cluster = 0;
    fat_dir_cursor_is_root = 0;
    fat_dir_cursor_valid = 1;
    return FAT_OK;
}

fat_status_t fat_dir_read_next(fat_dirent_t* entry, unsigned char* found) {
    unsigned char* dir_entry_ptr;
    unsigned int cluster_sector;
    fat_status_t status;

    if (!fat_dir_cursor_valid || entry == 0 || found == 0) {
        return FAT_ERR_FORMAT;
    }

    *found = 0;
    entry->is_valid = 0;

    while (fat_dir_cursor_is_root && fat_dir_cursor_sector < fat_dir_cursor_root_sectors) {
        fat_work_status = block_device_read(fat_params.root_sector + fat_dir_cursor_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        while (fat_dir_cursor_entry < 512 / 32) {
            dir_entry_ptr = &fat_buffer[fat_dir_cursor_entry * 32];
            fat_dir_cursor_entry++;

            if (dir_entry_ptr[0] == 0x00) {
                fat_dir_cursor_valid = 0;
                return FAT_OK;
            }

            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }

            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }

            fat_fill_dirent(dir_entry_ptr, entry);
            *found = 1;
            return FAT_OK;
        }

        fat_dir_cursor_entry = 0;
        fat_dir_cursor_sector++;
    }

    while (!fat_dir_cursor_is_root && !fat_cluster_is_eof(fat_dir_cursor_cluster)) {
        cluster_sector = fat_params.data_sector + ((fat_dir_cursor_cluster - 2) * fat_params.sectors_per_cluster);
        fat_work_status = block_device_read(cluster_sector + fat_dir_cursor_sector_in_cluster, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        while (fat_dir_cursor_entry < 512 / 32) {
            dir_entry_ptr = &fat_buffer[fat_dir_cursor_entry * 32];
            fat_dir_cursor_entry++;

            if (dir_entry_ptr[0] == 0x00) {
                fat_dir_cursor_valid = 0;
                return FAT_OK;
            }

            if (dir_entry_ptr[0] == '.' || is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }

            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }

            fat_fill_dirent(dir_entry_ptr, entry);
            *found = 1;
            return FAT_OK;
        }

        fat_dir_cursor_entry = 0;
        fat_dir_cursor_sector_in_cluster++;
        if (fat_dir_cursor_sector_in_cluster >= fat_params.sectors_per_cluster) {
            fat_dir_cursor_sector_in_cluster = 0;
            status = fat_next_cluster(fat_dir_cursor_cluster, &fat_dir_cursor_cluster);
            if (status != FAT_OK) {
                fat_dir_cursor_valid = 0;
                return status;
            }
        }
    }

    fat_dir_cursor_valid = 0;
    return FAT_OK;
}

fat_status_t fat_find_file_in_dir(const char* dirname, const char* filename, fat_dirent_t* entry) {
    fat_dirent_t dir_entry;
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int entry_idx;
    unsigned char* dir_entry_ptr;
    fat_status_t status;

    status = fat_find_file(dirname, &dir_entry);
    if (status != FAT_OK) {
        return status;
    }
    if (!dir_entry.is_dir || dir_entry.start_cluster < 2) {
        return FAT_ERR_NOTFOUND;
    }

    entry->is_valid = 0;
    cluster = dir_entry.start_cluster;

    while (!fat_cluster_is_eof(cluster)) {
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);

        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            fat_work_status = block_device_read(cluster_sector + sector_idx, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }

            for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
                dir_entry_ptr = &fat_buffer[entry_idx * 32];

                if (dir_entry_ptr[0] == 0x00) {
                    return FAT_ERR_NOTFOUND;
                }

                if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                    continue;
                }

                if (!is_valid_dirent(dir_entry_ptr[11])) {
                    continue;
                }

                fat_8_3_to_str(dir_entry_ptr, entry->filename);
                if (fat_name_equals(entry->filename, filename)) {
                    fat_fill_dirent(dir_entry_ptr, entry);
                    return FAT_OK;
                }
            }
        }

        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    return FAT_ERR_NOTFOUND;
}

static unsigned char fat_cluster_is_eof(unsigned int cluster) {
    return (unsigned char)(cluster < 2 || cluster >= 0xFFF8);
}

static fat_status_t fat_next_cluster(unsigned int cluster, unsigned int* next_cluster) {
    unsigned int fat_sector;
    unsigned int fat_offset;

    fat_sector = fat_volume_lba + fat_params.reserved_sectors + (cluster / 256);
    fat_offset = (cluster % 256) * 2;

    fat_work_status = block_device_read(fat_sector, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    *next_cluster = read_u16_le(&fat_buffer[fat_offset]);
    return FAT_OK;
}

static fat_status_t fat_set_cluster_value(unsigned int cluster, unsigned int value) {
    unsigned int fat_idx;
    unsigned int fat_sector;
    unsigned int fat_offset;

    if (cluster < 2 || cluster >= fat_params.cluster_count + 2) {
        return FAT_ERR_FORMAT;
    }

    for (fat_idx = 0; fat_idx < fat_params.num_fats; fat_idx++) {
        fat_sector = fat_volume_lba + fat_params.reserved_sectors +
                     (fat_idx * fat_params.sectors_per_fat) + (cluster / 256);
        fat_offset = (cluster % 256) * 2;

        fat_work_status = block_device_read(fat_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }
        write_u16_le(&fat_buffer[fat_offset], value);
        fat_work_status = block_device_write(fat_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }
    }

    return FAT_OK;
}

static fat_status_t fat_find_free_cluster(unsigned int* cluster) {
    unsigned int candidate;
    unsigned int fat_sector = 0xFFFF;
    unsigned int fat_offset;

    if (cluster == 0 || fat_params.cluster_count == 0) {
        return FAT_ERR_FORMAT;
    }

    for (candidate = 2; candidate < fat_params.cluster_count + 2; candidate++) {
        unsigned int next_sector = fat_volume_lba + fat_params.reserved_sectors + (candidate / 256);
        if (next_sector != fat_sector) {
            fat_sector = next_sector;
            fat_work_status = block_device_read(fat_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
        }

        fat_offset = (candidate % 256) * 2;
        if (read_u16_le(&fat_buffer[fat_offset]) == 0) {
            *cluster = candidate;
            return FAT_OK;
        }
    }

    return FAT_ERR_FORMAT;
}

static fat_status_t fat_count_free_clusters(unsigned int* free_clusters) {
    unsigned int candidate;
    unsigned int fat_sector = 0xFFFF;
    unsigned int fat_offset;
    unsigned int count = 0;

    if (free_clusters == 0 || fat_params.cluster_count == 0) {
        return FAT_ERR_FORMAT;
    }

    for (candidate = 2; candidate < fat_params.cluster_count + 2; candidate++) {
        unsigned int next_sector = fat_volume_lba + fat_params.reserved_sectors + (candidate / 256);
        if (next_sector != fat_sector) {
            fat_sector = next_sector;
            fat_work_status = block_device_read(fat_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
        }

        fat_offset = (candidate % 256) * 2;
        if (read_u16_le(&fat_buffer[fat_offset]) == 0) {
            count++;
        }
    }

    *free_clusters = count;
    return FAT_OK;
}

static fat_status_t fat_free_cluster_chain(unsigned int cluster) {
    fat_status_t status;
    unsigned int next_cluster;

    while (!fat_cluster_is_eof(cluster)) {
        status = fat_next_cluster(cluster, &next_cluster);
        if (status != FAT_OK) {
            return status;
        }

        status = fat_set_cluster_value(cluster, 0);
        if (status != FAT_OK) {
            return status;
        }

        cluster = next_cluster;
    }

    return FAT_OK;
}

fat_status_t fat_read_file_bytes(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read) {
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int sector_offset;
    unsigned int copy_count;
    unsigned int i;
    unsigned int total_read;
    unsigned long skip_bytes;
    unsigned long cluster_bytes;
    unsigned long bytes_left;
    fat_status_t status;

    if (!fat_params.valid || !entry->is_valid) {
        return FAT_ERR_FORMAT;
    }

    *bytes_read = 0;
    if (max_bytes == 0 || offset >= entry->file_size) {
        return FAT_OK;
    }

    cluster = entry->start_cluster;
    cluster_bytes = (unsigned long)fat_params.sectors_per_cluster * 512UL;
    skip_bytes = offset;
    while (skip_bytes >= cluster_bytes && !fat_cluster_is_eof(cluster)) {
        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
        skip_bytes -= cluster_bytes;
    }

    bytes_left = entry->file_size - offset;
    if (bytes_left > max_bytes) {
        bytes_left = max_bytes;
    }
    total_read = 0;

    while (bytes_left > 0 && !fat_cluster_is_eof(cluster)) {
        sector_idx = (unsigned int)(skip_bytes / 512U);
        sector_offset = (unsigned int)(skip_bytes % 512U);
        skip_bytes = 0;
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);

        while (sector_idx < fat_params.sectors_per_cluster && bytes_left > 0) {
            copy_count = 512U - sector_offset;
            if ((unsigned long)copy_count > bytes_left) {
                copy_count = (unsigned int)bytes_left;
            }

            if (copy_count == 512 && sector_offset == 0) {
                fat_work_status = block_device_read(cluster_sector + sector_idx, buffer + total_read);
                if (fat_work_status != BD_OK) {
                    return fat_status_from_block_status(fat_work_status);
                }
            } else {
                fat_work_status = block_device_read(cluster_sector + sector_idx, fat_buffer);
                if (fat_work_status != BD_OK) {
                    return fat_status_from_block_status(fat_work_status);
                }
                for (i = 0; i < copy_count; i++) {
                    buffer[total_read + i] = fat_buffer[sector_offset + i];
                }
            }

            total_read += copy_count;
            bytes_left -= copy_count;
            sector_offset = 0;
            sector_idx++;
        }

        if (bytes_left > 0) {
            status = fat_next_cluster(cluster, &cluster);
            if (status != FAT_OK) {
                return status;
            }
        }
    }

    *bytes_read = total_read;
    return FAT_OK;
}

#if defined(JRE8BOS_ENABLE_LEGACY_FAT_READ_FILE)
fat_status_t fat_read_file(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int* bytes_read) {
    unsigned long bytes_left;

    if (!entry->is_valid || offset >= entry->file_size) {
        *bytes_read = 0;
        return FAT_OK;
    }

    bytes_left = entry->file_size - offset;
    if (bytes_left > 0xFFFFUL) {
        bytes_left = 0xFFFFUL;
    }

    return fat_read_file_bytes(entry, offset, buffer, (unsigned int)bytes_left, bytes_read);
}
#endif

#if defined(JRE8BOS_ROM)
fat_status_t fat_build_sector_list(fat_dirent_t* entry, unsigned int* sectors, unsigned int max_sectors, unsigned int* sector_count) {
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int count = 0;
    unsigned long bytes_left;
    fat_status_t status;

    if (sector_count != 0) {
        *sector_count = 0;
    }

    if (!fat_params.valid || entry == 0 || !entry->is_valid || sectors == 0 || sector_count == 0) {
        return FAT_ERR_FORMAT;
    }

    bytes_left = entry->file_size;
    if (bytes_left == 0) {
        return FAT_OK;
    }

    cluster = entry->start_cluster;
    while (bytes_left > 0 && !fat_cluster_is_eof(cluster)) {
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster && bytes_left > 0; sector_idx++) {
            if (count >= max_sectors) {
                return FAT_ERR_DENIED;
            }

            sectors[count++] = cluster_sector + sector_idx;
            if (bytes_left > 512UL) {
                bytes_left -= 512UL;
            } else {
                bytes_left = 0;
            }
        }

        if (bytes_left > 0) {
            status = fat_next_cluster(cluster, &cluster);
            if (status != FAT_OK) {
                return status;
            }
        }
    }

    if (bytes_left != 0) {
        return FAT_ERR_FORMAT;
    }

    *sector_count = count;
    return FAT_OK;
}
#endif
