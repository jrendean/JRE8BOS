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

fat_status_t fat_rename_path(const char* old_path, const char* new_filename) {
    unsigned char old_parent_is_root;
    unsigned int old_parent_cluster;
    unsigned char new_parent_is_root;
    unsigned int new_parent_cluster;
    char old_filename[FAT_MAX_FILENAME];
    char new_leaf[FAT_MAX_FILENAME];
    unsigned char old_raw_name[11];
    unsigned char new_raw_name[11];
    unsigned int entry_lba;
    unsigned int entry_offset;
    fat_dirent_t existing;
    fat_status_t status;

    if (old_path == 0 || old_path[0] == '\0' ||
        new_filename == 0 || new_filename[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }
    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }

    status = fat_resolve_parent(old_path, &old_parent_is_root, &old_parent_cluster, old_filename, sizeof(old_filename));
    if (status != FAT_OK) {
        return status;
    }
    if (fat_path_separator(new_filename) != 0) {
        status = fat_resolve_parent(new_filename, &new_parent_is_root, &new_parent_cluster, new_leaf, sizeof(new_leaf));
        if (status != FAT_OK) {
            return status;
        }
        if (old_parent_is_root != new_parent_is_root || old_parent_cluster != new_parent_cluster) {
            return FAT_ERR_DENIED;
        }
    } else {
        if (!fat_copy_path_part(new_leaf, sizeof(new_leaf), new_filename, 0)) {
            return FAT_ERR_NOTFOUND;
        }
    }

    if (!fat_format_8_3_name(old_filename, old_raw_name) ||
        !fat_format_8_3_name(new_leaf, new_raw_name)) {
        return FAT_ERR_NOTFOUND;
    }
    if (fat_raw_name_equals(old_raw_name, new_raw_name)) {
        return FAT_OK;
    }

    status = fat_find_in_location(old_parent_is_root, old_parent_cluster, new_leaf, &existing, 0, 0);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }

    status = fat_find_in_location(old_parent_is_root, old_parent_cluster, old_filename, 0, &entry_lba, &entry_offset);
    if (status != FAT_OK) {
        return status;
    }
    return fat_rename_at_lba(entry_lba, 1, old_raw_name, new_raw_name);
}
