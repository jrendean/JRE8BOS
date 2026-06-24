#include "fat_read.h"
#include "block_device.h"
#include <string.h>

static unsigned char boot_sector[512];
static unsigned char fat_buffer[512];
static fat_params_t fat_params;

static void strncpy_safe(char* dst, const char* src, unsigned int maxlen) {
    unsigned int i;
    for (i = 0; i < maxlen - 1 && src[i] != '\0'; i++) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

static unsigned int read_u16_le(const unsigned char* buf) {
    return (unsigned int)buf[0] | ((unsigned int)buf[1] << 8);
}

static unsigned int read_u32_le(const unsigned char* buf) {
    return (unsigned int)buf[0] | 
           ((unsigned int)buf[1] << 8) |
           ((unsigned int)buf[2] << 16) |
           ((unsigned int)buf[3] << 24);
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

fat_status_t fat_init(void) {
    block_device_status_t bd_status;

    fat_params.valid = 0;

    bd_status = block_device_read(0, boot_sector);
    if (bd_status != BD_OK) {
        return FAT_ERR_READ;
    }

    if (boot_sector[510] != 0x55 || boot_sector[511] != 0xAA) {
        return FAT_ERR_FORMAT;
    }

    fat_params.bytes_per_sector = read_u16_le(&boot_sector[11]);
    fat_params.sectors_per_cluster = boot_sector[13];
    fat_params.reserved_sectors = read_u16_le(&boot_sector[14]);
    fat_params.num_fats = boot_sector[16];
    fat_params.root_entries = read_u16_le(&boot_sector[17]);
    fat_params.sectors_per_fat = read_u16_le(&boot_sector[22]);

    if (fat_params.bytes_per_sector != 512 || 
        fat_params.sectors_per_cluster == 0 ||
        fat_params.num_fats == 0) {
        return FAT_ERR_FORMAT;
    }

    fat_params.root_sector = fat_params.reserved_sectors + 
                             (fat_params.num_fats * fat_params.sectors_per_fat);
    
    fat_params.data_sector = fat_params.root_sector + 
                             ((fat_params.root_entries * 32 + 511) / 512);

    fat_params.valid = 1;
    return FAT_OK;
}

fat_status_t fat_find_file(const char* filename, fat_dirent_t* entry) {
    unsigned int dir_sector;
    unsigned int dir_entries_per_sector;
    unsigned int entry_idx;
    unsigned int root_sectors;
    unsigned char* dir_entry_ptr;
    unsigned char found = 0;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }

    entry->is_valid = 0;
    dir_entries_per_sector = 512 / 32;
    root_sectors = (fat_params.root_entries * 32 + 511) / 512;

    for (dir_sector = 0; dir_sector < root_sectors; dir_sector++) {
        if (block_device_read(fat_params.root_sector + dir_sector, fat_buffer) != BD_OK) {
            return FAT_ERR_READ;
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

            if (strcmp(entry->filename, filename) == 0) {
                entry->file_size = read_u32_le(&dir_entry_ptr[28]);
                entry->start_cluster = read_u16_le(&dir_entry_ptr[26]);
                entry->is_dir = (dir_entry_ptr[11] & 0x10) != 0;
                entry->is_valid = 1;
                return FAT_OK;
            }
        }
    }

    return FAT_ERR_NOTFOUND;
}

fat_status_t fat_list_files(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count) {
    unsigned int dir_sector;
    unsigned int dir_entries_per_sector;
    unsigned int entry_idx;
    unsigned int root_sectors;
    unsigned int file_count;
    unsigned char* dir_entry_ptr;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }

    file_count = 0;
    dir_entries_per_sector = 512 / 32;
    root_sectors = (fat_params.root_entries * 32 + 511) / 512;

    for (dir_sector = 0; dir_sector < root_sectors && file_count < max_entries; dir_sector++) {
        if (block_device_read(fat_params.root_sector + dir_sector, fat_buffer) != BD_OK) {
            return FAT_ERR_READ;
        }

        for (entry_idx = 0; entry_idx < dir_entries_per_sector && file_count < max_entries; entry_idx++) {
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

            fat_8_3_to_str(dir_entry_ptr, entries[file_count].filename);
            entries[file_count].file_size = read_u32_le(&dir_entry_ptr[28]);
            entries[file_count].start_cluster = read_u16_le(&dir_entry_ptr[26]);
            entries[file_count].is_dir = (dir_entry_ptr[11] & 0x10) != 0;
            entries[file_count].is_valid = 1;
            
            file_count++;
        }
    }

    *count = file_count;
    return FAT_OK;
}

fat_status_t fat_read_file(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int* bytes_read) {
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int fat_sector;
    unsigned int fat_offset;
    unsigned int bytes_to_read;
    unsigned int bytes_remaining;
    unsigned int clusters_to_skip;
    unsigned int bytes_in_cluster;
    unsigned int copy_count;

    if (!fat_params.valid || !entry->is_valid) {
        return FAT_ERR_FORMAT;
    }

    *bytes_read = 0;
    cluster = entry->start_cluster;
    bytes_in_cluster = fat_params.sectors_per_cluster * 512;
    bytes_remaining = entry->file_size;
    clusters_to_skip = offset / bytes_in_cluster;

    if (offset >= entry->file_size) {
        return FAT_OK;
    }

    while (clusters_to_skip > 0 && cluster != 0xFFF && cluster != 0xFFFF) {
        fat_sector = fat_params.reserved_sectors + (cluster / 256);
        fat_offset = (cluster % 256) * 2;

        if (block_device_read(fat_sector, fat_buffer) != BD_OK) {
            return FAT_ERR_READ;
        }

        cluster = read_u16_le(&fat_buffer[fat_offset]);
        clusters_to_skip--;
        bytes_remaining -= bytes_in_cluster;
    }

    if (cluster == 0 || cluster == 0xFFF || cluster == 0xFFFF) {
        return FAT_OK;
    }

    bytes_to_read = entry->file_size - offset;
    if (bytes_to_read > 512) {
        bytes_to_read = 512;
    }

    cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);

    if (block_device_read(cluster_sector, buffer) != BD_OK) {
        return FAT_ERR_READ;
    }

    copy_count = bytes_to_read > 512 ? 512 : bytes_to_read;
    *bytes_read = copy_count;
    return FAT_OK;
}