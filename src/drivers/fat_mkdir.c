#include "fat_internal.h"

static fat_status_t fat_create_dir_entry_at_lba(unsigned int lba,
                                                unsigned int sector_count,
                                                const unsigned char* raw_name,
                                                unsigned int start_cluster) {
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
            fat_fill_raw_entry(dir_entry_ptr, raw_name, FAT_ATTR_DIRECTORY, start_cluster, 0);
            fat_work_status = block_device_write(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            return FAT_OK;
        }
    }
    return FAT_ERR_FORMAT;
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
    status = fat_create_dir_entry_at_lba(lba, sector_count, raw_name, cluster);
    if (status != FAT_OK) {
        fat_set_cluster_value(cluster, 0);
    }
    return status;
}

static fat_status_t fat_mkdir_root(const char* dirname) {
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

fat_status_t fat_mkdir_path(const char* path) {
    const char* sep;
    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }
    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_mkdir_root(path);
    }
    return FAT_ERR_NOTFOUND;
}
