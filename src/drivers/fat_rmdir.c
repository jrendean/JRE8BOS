#include "fat_internal.h"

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
                if (dir_entry_ptr[0] == '.' && (dir_entry_ptr[1] == ' ' || dir_entry_ptr[1] == '.')) {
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

static fat_status_t fat_rmdir_root(const char* dirname) {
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

fat_status_t fat_rmdir_path(const char* path) {
    const char* sep;
    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }
    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_rmdir_root(path);
    }
    return FAT_ERR_NOTFOUND;
}
