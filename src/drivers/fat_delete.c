#include "fat_internal.h"

static fat_status_t fat_delete_file_zero_at_lba(unsigned int lba,
                                                unsigned int offset,
                                                const unsigned char* raw_name) {
    unsigned char* entry;
    unsigned int start_cluster;
    fat_status_t status = fat_reload_entry(lba, offset, raw_name);
    if (status != FAT_OK) return status;
    entry = &fat_buffer[offset];
    if ((entry[11] & (FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN |
                      FAT_ATTR_SYSTEM | FAT_ATTR_DIRECTORY)) != 0) {
        return FAT_ERR_DENIED;
    }
    start_cluster = read_u16_le(&entry[26]);
    /* Commit deletion before freeing its data chain, as before. */
    entry[0] = 0xE5;
    fat_work_status = block_device_write(lba, fat_buffer);
    if (fat_work_status != BD_OK) return fat_status_from_block_status(fat_work_status);
    if (start_cluster >= 2) return fat_free_cluster_chain(start_cluster);
    return FAT_OK;
}
fat_status_t fat_delete_file_zero_path(const char* path) {
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    char filename[FAT_MAX_FILENAME];
    unsigned char raw_name[11];
    unsigned int entry_lba;
    unsigned int entry_offset;
    fat_status_t status;

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }
    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }

    status = fat_resolve_parent(path, &parent_is_root, &parent_cluster, filename, sizeof(filename));
    if (status != FAT_OK) {
        return status;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_find_in_location(parent_is_root, parent_cluster, filename, 0, &entry_lba, &entry_offset);
    if (status != FAT_OK) {
        return status;
    }
    return fat_delete_file_zero_at_lba(entry_lba, entry_offset, raw_name);
}
