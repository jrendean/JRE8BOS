#include "fat_internal.h"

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

static fat_status_t fat_mkdir_in_location(unsigned char parent_is_root,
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
    status = fat_add_entry_to_location(parent_is_root,
                                       parent_cluster,
                                       raw_name,
                                       FAT_ATTR_DIRECTORY,
                                       cluster,
                                       0);
    if (status != FAT_OK) {
        fat_set_cluster_value(cluster, 0);
    }
    return status;
}

fat_status_t fat_mkdir_path(const char* path) {
    fat_dirent_t existing;
    fat_status_t status;
    unsigned char raw_name[11];
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    char dirname[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }
    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    status = fat_resolve_parent(path, &parent_is_root, &parent_cluster, dirname, sizeof(dirname));
    if (status != FAT_OK) {
        return status;
    }
    if (!fat_format_8_3_name(dirname, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_find_in_location(parent_is_root, parent_cluster, dirname, &existing, 0, 0);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }
    return fat_mkdir_in_location(parent_is_root, parent_cluster, raw_name);
}
