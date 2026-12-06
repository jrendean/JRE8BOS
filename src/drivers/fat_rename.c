#include "fat_internal.h"
static const char* fat_path_separator(const char* path) {
    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            return path;
        }
        path++;
    }

    return 0;
}


static fat_status_t fat_rename_at_lba(unsigned int lba,
                                      unsigned int offset,
                                      const unsigned char* old_raw_name,
                                      const unsigned char* new_raw_name) {
    unsigned char* entry;
    unsigned int i;
    fat_status_t status = fat_reload_entry(lba, offset, old_raw_name);
    if (status != FAT_OK) return status;
    entry = &fat_buffer[offset];
    if ((entry[11] & (FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN |
                      FAT_ATTR_SYSTEM | FAT_ATTR_VOLUME)) != 0) {
        return FAT_ERR_DENIED;
    }
    for (i = 0; i < 11; i++) entry[i] = new_raw_name[i];
    fat_work_status = block_device_write(lba, fat_buffer);
    return fat_status_from_block_status(fat_work_status);
}
fat_status_t fat_rename_path(const char* old_path, const char* new_filename) {
    unsigned char old_parent_is_root;
    unsigned int old_parent_cluster;
    unsigned char new_parent_is_root;
    unsigned int new_parent_cluster;
    char old_filename[FAT_MAX_FILENAME];
    char new_leaf[FAT_MAX_FILENAME];
    const char* new_name = new_filename;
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
        new_name = new_leaf;
    }

    if (!fat_format_8_3_name(old_filename, old_raw_name) ||
        !fat_format_8_3_name(new_name, new_raw_name)) {
        return FAT_ERR_NOTFOUND;
    }
    if (fat_raw_name_equals(old_raw_name, new_raw_name)) {
        return FAT_OK;
    }

    status = fat_find_in_location(old_parent_is_root, old_parent_cluster, new_name, &existing, 0, 0);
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
    return fat_rename_at_lba(entry_lba, entry_offset, old_raw_name, new_raw_name);
}
