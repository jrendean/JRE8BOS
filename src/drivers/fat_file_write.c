#include "fat_internal.h"

static fat_status_t fat_create_file_entry_at_lba(unsigned int lba,
                                                 unsigned int sector_count,
                                                 const unsigned char* raw_name,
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

            fat_fill_raw_entry(dir_entry_ptr, raw_name, FAT_ATTR_ARCHIVE, start_cluster, file_size);

            fat_work_status = block_device_write(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            return FAT_OK;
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

    status = fat_create_file_entry_at_lba(lba, sector_count, raw_name, cluster, length);
    if (status != FAT_OK) {
        fat_set_cluster_value(cluster, 0);
    }
    return status;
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

static fat_status_t fat_write_file_new_in_dir(const char* dirname,
                                              const char* filename,
                                              const unsigned char* data,
                                              unsigned int length) {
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
