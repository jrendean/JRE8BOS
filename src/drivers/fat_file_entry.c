#include "fat_internal.h"

fat_status_t fat_find_entry_location_path(const char* path,
                                          fat_dirent_t* entry,
                                          unsigned int* entry_lba,
                                          unsigned int* entry_offset) {
    char filename[FAT_MAX_FILENAME];
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    fat_status_t status;

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_resolve_parent(path, &parent_is_root, &parent_cluster, filename, sizeof(filename));
    if (status != FAT_OK) {
        return status;
    }
    return fat_find_in_location(parent_is_root, parent_cluster, filename, entry, entry_lba, entry_offset);
}

fat_status_t fat_update_file_entry(unsigned int entry_lba,
                                   unsigned int entry_offset,
                                   unsigned int start_cluster,
                                   unsigned long file_size) {
    fat_timestamp_t timestamp;

    fat_work_status = block_device_read(entry_lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    fat_timestamp_get(&timestamp);
    fat_write_u16_le(&fat_buffer[entry_offset + 22], timestamp.time);
    fat_write_u16_le(&fat_buffer[entry_offset + 24], timestamp.date);
    fat_write_u16_le(&fat_buffer[entry_offset + 26], start_cluster);
    fat_write_u32_le(&fat_buffer[entry_offset + 28], file_size);

    fat_work_status = block_device_write(entry_lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    return FAT_OK;
}
