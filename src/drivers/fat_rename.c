#include "fat_internal.h"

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
