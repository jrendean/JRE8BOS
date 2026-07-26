#include "fat_internal.h"

fat_status_t fat_set_attributes_path(const char* path, unsigned char set_mask, unsigned char clear_mask) {
    fat_dirent_t entry;
    fat_status_t status;
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    char filename[FAT_MAX_FILENAME];
    unsigned int entry_lba;
    unsigned int entry_offset;
    unsigned char attributes;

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
    status = fat_find_in_location(parent_is_root,
                                  parent_cluster,
                                  filename,
                                  &entry,
                                  &entry_lba,
                                  &entry_offset);
    if (status != FAT_OK) {
        return status;
    }
    if ((entry.attributes & FAT_ATTR_VOLUME) != 0) {
        return FAT_ERR_DENIED;
    }

    fat_work_status = block_device_read(entry_lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }
    attributes = fat_buffer[entry_offset + 11];
    attributes = (unsigned char)((attributes | set_mask) & (unsigned char)~clear_mask);
    fat_buffer[entry_offset + 11] = attributes;
    fat_work_status = block_device_write(entry_lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }
    return FAT_OK;
}
