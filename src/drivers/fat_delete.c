#include "fat_internal.h"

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

static fat_status_t fat_delete_file_zero_root(const char* filename) {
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

fat_status_t fat_delete_file_zero_path(const char* path) {
    const char* sep;
    char dirname[FAT_MAX_FILENAME];
    char filename[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_delete_file_zero_root(path);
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
