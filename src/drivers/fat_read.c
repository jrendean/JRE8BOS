#include "fat_read.h"
#include "fat_internal.h"
#include "block_device.h"
#include <string.h>

#if defined(_6502) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#pragma bss-name(push, "HIGHBSS")
#endif

unsigned char boot_sector[512];
unsigned char fat_buffer[512];
fat_params_t fat_params;
static unsigned int fat_work_dir_sector;
static unsigned int fat_work_dir_entries_per_sector;
static unsigned int fat_work_entry_idx;
static unsigned int fat_work_root_sectors;
static unsigned char* fat_work_dir_entry_ptr;
block_device_status_t fat_work_status;
unsigned int fat_volume_lba;
static unsigned int fat_dir_cursor_sector;
static unsigned int fat_dir_cursor_entry;
static unsigned int fat_dir_cursor_root_sectors;
static unsigned int fat_dir_cursor_cluster;
static unsigned int fat_dir_cursor_sector_in_cluster;
static unsigned char fat_dir_cursor_is_root;
static unsigned char fat_dir_cursor_valid;
static fat_media_info_t fat_cached_media_info;
static unsigned char fat_media_info_cache_valid;
#if defined(DEBUGOUTPUT)
static fat_diag_t fat_diag;
#endif

#if defined(_6502) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#pragma bss-name(pop)
#endif

#define FAT_MAX_DATA_CLUSTERS 0xFFF5U

static fat_status_t fat_count_free_clusters(unsigned int* free_clusters);

#if defined(DEBUGOUTPUT)
void fat_get_diag(fat_diag_t* diag) {
    if (diag == 0) {
        return;
    }

    memcpy(diag, &fat_diag, sizeof(fat_diag_t));
}
#endif

fat_status_t fat_status_from_block_status(block_device_status_t status) {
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

unsigned int read_u16_le(const unsigned char* buf) {
    return (unsigned int)buf[0] | ((unsigned int)buf[1] << 8);
}

unsigned long read_u32_le(const unsigned char* buf) {
    return (unsigned long)buf[0] |
           ((unsigned long)buf[1] << 8) |
           ((unsigned long)buf[2] << 16) |
           ((unsigned long)buf[3] << 24);
}

unsigned char is_lfn_entry(unsigned char attr) {
    return (unsigned char)((attr & 0x0F) == 0x0F);
}

unsigned char is_valid_dirent(unsigned char attr) {
    return (unsigned char)((attr & 0x08) == 0 && (attr & 0x80) == 0);
}

unsigned char is_deleted(unsigned char first_char) {
    return (unsigned char)(first_char == 0xE5);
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

char fat_upper_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }

    return c;
}

unsigned char fat_name_equals(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (fat_upper_char(*a) != fat_upper_char(*b)) {
            return 0;
        }
        a++;
        b++;
    }

    return (unsigned char)(*a == '\0' && *b == '\0');
}

static unsigned char fat_is_valid_name_char(char c) {
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
        return 1;
    }
    switch (c) {
        case '$': case '%': case '\'': case '-': case '_': case '@': case '~': case '`':
        case '!': case '(': case ')': case '{': case '}': case '^': case '#': case '&':
            return 1;
    }
    return 0;
}

unsigned char fat_format_8_3_name(const char* filename, unsigned char* out) {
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

unsigned char fat_raw_name_equals(const unsigned char* entry, const unsigned char* raw_name) {
    unsigned int i;
    for (i = 0; i < 11; i++) {
        if (entry[i] != raw_name[i]) {
            return 0;
        }
    }
    return 1;
}

const char* fat_path_separator(const char* path) {
    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            return path;
        }
        path++;
    }

    return 0;
}

static const char* fat_next_path_part(const char* path, char* part, unsigned int max_len) {
    unsigned int len = 0;

    while (*path == '/' || *path == '\\') {
        path++;
    }
    while (*path != '\0' && *path != '/' && *path != '\\') {
        if (len >= max_len - 1) {
            return 0;
        }
        part[len++] = *path++;
    }
    part[len] = '\0';

    while (*path == '/' || *path == '\\') {
        path++;
    }
    return path;
}

unsigned char fat_copy_path_part(char* dst, unsigned int max_len, const char* start, const char* end) {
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

fat_status_t fat_find_in_location(unsigned char is_root,
                                  unsigned int dir_cluster,
                                  const char* filename,
                                  fat_dirent_t* entry,
                                  unsigned int* entry_lba,
                                  unsigned int* entry_offset) {
    unsigned char raw_name[11];
    unsigned int dir_sector;
    unsigned int entry_idx;
    unsigned int root_sectors;
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned char* dir_entry_ptr;
    fat_status_t status;

    if (!fat_params.valid || filename == 0 || filename[0] == '\0') {
        return FAT_ERR_FORMAT;
    }
    if (entry != 0) {
        entry->is_valid = 0;
    }

    if (filename[0] == '.' && filename[1] == '\0') {
        if (is_root) {
            return FAT_ERR_NOTFOUND;
        }
        if (entry != 0) {
            entry->filename[0] = '.';
            entry->filename[1] = '\0';
            entry->file_size = 0;
            entry->start_cluster = dir_cluster;
            entry->write_time = 0;
            entry->write_date = 0;
            entry->attributes = FAT_ATTR_DIRECTORY;
            entry->is_dir = 1;
            entry->is_valid = 1;
        }
        return FAT_OK;
    }

    if (filename[0] == '.' && filename[1] == '.' && filename[2] == '\0') {
        if (is_root) {
            return FAT_ERR_NOTFOUND;
        }
        for (dir_sector = 0; dir_sector < fat_params.sectors_per_cluster; dir_sector++) {
            cluster_sector = fat_params.data_sector + ((dir_cluster - 2) * fat_params.sectors_per_cluster);
            fat_work_status = block_device_read(cluster_sector + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
                dir_entry_ptr = &fat_buffer[entry_idx * 32];
                if (dir_entry_ptr[0] == 0x00) {
                    return FAT_ERR_NOTFOUND;
                }
                if (dir_entry_ptr[0] == '.' && dir_entry_ptr[1] == '.') {
                    if (entry != 0) {
                        fat_fill_dirent(dir_entry_ptr, entry);
                    }
                    return FAT_OK;
                }
            }
        }
        return FAT_ERR_NOTFOUND;
    }

    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    if (is_root) {
        root_sectors = (fat_params.root_entries * 32 + 511) / 512;
        for (dir_sector = 0; dir_sector < root_sectors; dir_sector++) {
            fat_work_status = block_device_read(fat_params.root_sector + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
                dir_entry_ptr = &fat_buffer[entry_idx * 32];
                if (dir_entry_ptr[0] == 0x00) {
                    return FAT_ERR_NOTFOUND;
                }
                if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11]) ||
                    !is_valid_dirent(dir_entry_ptr[11]) ||
                    !fat_raw_name_equals(dir_entry_ptr, raw_name)) {
                    continue;
                }
                if (entry != 0) {
                    fat_fill_dirent(dir_entry_ptr, entry);
                }
                if (entry_lba != 0) {
                    *entry_lba = fat_params.root_sector + dir_sector;
                }
                if (entry_offset != 0) {
                    *entry_offset = entry_idx * 32;
                }
                return FAT_OK;
            }
        }
        return FAT_ERR_NOTFOUND;
    }

    cluster = dir_cluster;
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
                if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11]) ||
                    !is_valid_dirent(dir_entry_ptr[11]) ||
                    !fat_raw_name_equals(dir_entry_ptr, raw_name)) {
                    continue;
                }
                if (entry != 0) {
                    fat_fill_dirent(dir_entry_ptr, entry);
                }
                if (entry_lba != 0) {
                    *entry_lba = cluster_sector + sector_idx;
                }
                if (entry_offset != 0) {
                    *entry_offset = entry_idx * 32;
                }
                return FAT_OK;
            }
        }
        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    return FAT_ERR_NOTFOUND;
}

fat_status_t fat_resolve_parent(const char* path,
                                unsigned char* parent_is_root,
                                unsigned int* parent_cluster,
                                char* filename,
                                unsigned int filename_len) {
    char part[FAT_MAX_FILENAME];
    const char* next;
    unsigned char is_root = 1;
    unsigned int cluster = 0;
    fat_dirent_t entry;
    fat_status_t status;

    if (path == 0 || path[0] == '\0' || parent_is_root == 0 ||
        parent_cluster == 0 || filename == 0 || filename_len == 0) {
        return FAT_ERR_NOTFOUND;
    }

    next = fat_next_path_part(path, part, sizeof(part));
    if (next == 0 || part[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    while (*next != '\0') {
        if (part[0] == '.' && part[1] == '\0') {
            next = fat_next_path_part(next, part, sizeof(part));
            if (next == 0 || part[0] == '\0') {
                return FAT_ERR_NOTFOUND;
            }
            continue;
        }

        status = fat_find_in_location(is_root, cluster, part, &entry, 0, 0);
        if (status != FAT_OK) {
            return status;
        }
        if (!entry.is_dir) {
            return FAT_ERR_NOTFOUND;
        }
        if (part[0] == '.' && part[1] == '.' && part[2] == '\0' && entry.start_cluster == 0) {
            is_root = 1;
            cluster = 0;
        } else {
            is_root = 0;
            cluster = entry.start_cluster;
        }

        next = fat_next_path_part(next, part, sizeof(part));
        if (next == 0 || part[0] == '\0') {
            return FAT_ERR_NOTFOUND;
        }
    }

    if (!fat_copy_path_part(filename, filename_len, part, 0)) {
        return FAT_ERR_NOTFOUND;
    }
    *parent_is_root = is_root;
    *parent_cluster = cluster;
    return FAT_OK;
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
    if (sectors_per_cluster == 0 || sectors_per_cluster > 64) {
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

void fat_fill_dirent(const unsigned char* dir_entry_ptr, fat_dirent_t* entry) {
    fat_8_3_to_str(dir_entry_ptr, entry->filename);
    entry->file_size = read_u32_le(&dir_entry_ptr[28]);
    entry->start_cluster = read_u16_le(&dir_entry_ptr[26]);
    entry->write_time = read_u16_le(&dir_entry_ptr[22]);
    entry->write_date = read_u16_le(&dir_entry_ptr[24]);
    entry->attributes = dir_entry_ptr[11];
    entry->is_dir = (entry->attributes & FAT_ATTR_DIRECTORY) != 0;
    entry->is_valid = 1;
}

fat_status_t fat_init(void) {
    unsigned char partition_idx;
    unsigned char found_partition = 0;
    unsigned int cluster_count;
    unsigned int addressable_clusters;
#if defined(DEBUGOUTPUT)
    memset(&fat_diag, 0, sizeof(fat_diag_t));
    fat_diag.last_status = FAT_ERR_FORMAT;
#endif

    fat_params.valid = 0;
    fat_media_info_cache_valid = 0;
    fat_volume_lba = 0;

    fat_work_status = block_device_read(0, boot_sector);
    if (fat_work_status != BD_OK) {
#if defined(DEBUGOUTPUT)
        fat_diag.last_status = fat_status_from_block_status(fat_work_status);
#endif
        return fat_status_from_block_status(fat_work_status);
    }

    if (boot_sector[510] != 0x55 || boot_sector[511] != 0xAA) {
#if defined(DEBUGOUTPUT)
        fat_diag.last_status = FAT_ERR_FORMAT;
#endif
        return FAT_ERR_FORMAT;
    }

#if defined(DEBUGOUTPUT)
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

#if defined(DEBUGOUTPUT)
            fat_diag.partition_type = partition_type;
            fat_diag.partition_lba = (unsigned int)partition_lba;
#endif

            fat_work_status = block_device_read((unsigned int)partition_lba, boot_sector);
            if (fat_work_status != BD_OK) {
#if defined(DEBUGOUTPUT)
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
#if defined(DEBUGOUTPUT)
            fat_diag.source = 2;
#endif
            found_partition = 1;
            break;
        }

        if (!found_partition) {
#if defined(DEBUGOUTPUT)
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
#if defined(DEBUGOUTPUT)
        fat_diag.last_status = FAT_ERR_FORMAT;
#endif
        return FAT_ERR_FORMAT;
    }

    fat_params.root_sector = fat_volume_lba + fat_params.reserved_sectors + 
                             (fat_params.num_fats * fat_params.sectors_per_fat);
    
    fat_params.data_sector = fat_params.root_sector + 
                             ((fat_params.root_entries * 32 + 511) / 512);

    if (fat_params.data_sector >= 0xFFFFU) {
#if defined(DEBUGOUTPUT)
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
#if defined(DEBUGOUTPUT)
        fat_diag.last_status = FAT_ERR_FORMAT;
#endif
        return FAT_ERR_FORMAT;
    }

#if defined(DEBUGOUTPUT)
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
    char filename[FAT_MAX_FILENAME];
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    fat_status_t status;

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_resolve_parent(path, &parent_is_root, &parent_cluster, filename, sizeof(filename));
    if (status != FAT_OK) {
        return status;
    }
    return fat_find_in_location(parent_is_root, parent_cluster, filename, entry, 0, 0);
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
    if (fat_media_info_cache_valid) {
        *info = fat_cached_media_info;
        return FAT_OK;
    }

    status = fat_count_free_clusters(&free_clusters);
    if (status != FAT_OK) {
        return status;
    }

    fat_cached_media_info.valid = fat_params.valid;
    fat_cached_media_info.fat_bits = 16;
    fat_cached_media_info.sectors_per_cluster = fat_params.sectors_per_cluster;
    fat_cached_media_info.num_fats = fat_params.num_fats;
    fat_cached_media_info.high_capacity = block_device_is_high_capacity();
    fat_cached_media_info.bytes_per_sector = fat_params.bytes_per_sector;
    fat_cached_media_info.reserved_sectors = fat_params.reserved_sectors;
    fat_cached_media_info.root_entries = fat_params.root_entries;
    fat_cached_media_info.sectors_per_fat = fat_params.sectors_per_fat;
    fat_cached_media_info.cluster_count = fat_params.cluster_count;
    fat_cached_media_info.free_clusters = free_clusters;
    fat_cached_media_info.volume_lba = fat_volume_lba;
    fat_cached_media_info.root_sector = fat_params.root_sector;
    fat_cached_media_info.data_sector = fat_params.data_sector;
    fat_media_info_cache_valid = 1;
    *info = fat_cached_media_info;

    return FAT_OK;
}

void fat_invalidate_media_info_cache(void) {
    fat_media_info_cache_valid = 0;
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
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    char filename[FAT_MAX_FILENAME];

    if (dirname == 0 || dirname[0] == '\0') {
        return fat_dir_open_root();
    }

    if ((dirname[0] == '/' || dirname[0] == '\\') && dirname[1] == '\0') {
        return fat_dir_open_root();
    }

    status = fat_resolve_parent(dirname, &parent_is_root, &parent_cluster, filename, sizeof(filename));
    if (status != FAT_OK) {
        fat_dir_cursor_valid = 0;
        return status;
    }

    status = fat_find_in_location(parent_is_root, parent_cluster, filename, &dir_entry, 0, 0);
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

unsigned char fat_cluster_is_eof(unsigned int cluster) {
    return (unsigned char)(cluster < 2 || cluster >= 0xFFF8);
}

fat_status_t fat_next_cluster(unsigned int cluster, unsigned int* next_cluster) {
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

fat_status_t fat_read_file_bytes(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read) {
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int sector_offset;
    unsigned int copy_count;
    unsigned int i;
    unsigned int total_read;
    unsigned int file_size16;
    unsigned int skip_bytes;
    unsigned int cluster_bytes;
    unsigned int bytes_left;
    fat_status_t status;

    if (!fat_params.valid || !entry->is_valid) {
        return FAT_ERR_FORMAT;
    }

    *bytes_read = 0;
    if (max_bytes == 0) {
        return FAT_OK;
    }
    if (entry->file_size <= 0xFFFFUL) {
        file_size16 = (unsigned int)entry->file_size;
        if (offset >= file_size16) {
            return FAT_OK;
        }
        bytes_left = file_size16 - offset;
        if (bytes_left > max_bytes) {
            bytes_left = max_bytes;
        }
    } else {
        bytes_left = max_bytes;
    }

    if (bytes_left == 0) {
        return FAT_OK;
    }

    cluster = entry->start_cluster;
    cluster_bytes = (unsigned int)fat_params.sectors_per_cluster * 512U;
    skip_bytes = offset;
    while (skip_bytes >= cluster_bytes && !fat_cluster_is_eof(cluster)) {
        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
        skip_bytes -= cluster_bytes;
    }

    total_read = 0;

    while (bytes_left > 0 && !fat_cluster_is_eof(cluster)) {
        sector_idx = (unsigned int)(skip_bytes / 512U);
        sector_offset = (unsigned int)(skip_bytes % 512U);
        skip_bytes = 0;
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);

        while (sector_idx < fat_params.sectors_per_cluster && bytes_left > 0) {
            copy_count = 512U - sector_offset;
            if (copy_count > bytes_left) {
                copy_count = bytes_left;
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
