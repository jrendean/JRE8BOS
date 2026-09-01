#include "fat_internal.h"

fat_status_t fat_append_file_path(const char* path, const unsigned char* data, unsigned int length) {
    fat_dirent_t entry;
    fat_status_t status;
    unsigned int entry_lba;
    unsigned int entry_offset;
    unsigned int cluster;
    unsigned int next_cluster;
    unsigned int new_cluster;
    unsigned int cluster_bytes;
    unsigned int offset_in_cluster;
    unsigned int sector_idx;
    unsigned int sector_offset;
    unsigned int cluster_sector;
    unsigned int data_idx = 0;
    unsigned int copy_count;
    unsigned int i;

    if (path == 0 || path[0] == '\0' || data == 0 || length == 0) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_entry_location_path(path, &entry, &entry_lba, &entry_offset);
    if (status == FAT_ERR_NOTFOUND) {
        return fat_write_file_new_path(path, data, length);
    }
    if (status != FAT_OK) {
        return status;
    }
    if (entry.is_dir ||
        (entry.attributes & (FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN | FAT_ATTR_SYSTEM)) != 0 ||
        entry.file_size > 0xFFFFUL ||
        entry.file_size + (unsigned long)length > 0xFFFFUL) {
        return FAT_ERR_DENIED;
    }

    if (entry.start_cluster < 2) {
        status = fat_write_data_to_new_chain(data, length, &new_cluster);
        if (status != FAT_OK) {
            return status;
        }
        status = fat_update_file_entry(entry_lba, entry_offset, new_cluster, length);
        if (status != FAT_OK) {
            fat_free_cluster_chain(new_cluster);
        }
        return status;
    }

    cluster_bytes = (unsigned int)fat_params.sectors_per_cluster * 512U;
    cluster = entry.start_cluster;
    offset_in_cluster = (unsigned int)entry.file_size;
    while (offset_in_cluster >= cluster_bytes) {
        offset_in_cluster -= cluster_bytes;
        status = fat_next_cluster(cluster, &next_cluster);
        if (status != FAT_OK) {
            return status;
        }
        if (fat_cluster_is_eof(next_cluster)) {
            break;
        }
        cluster = next_cluster;
    }

    if (offset_in_cluster == cluster_bytes || fat_cluster_is_eof(cluster)) {
        offset_in_cluster = 0;
    }

    while (data_idx < length) {
        if (offset_in_cluster == 0 && data_idx != 0) {
            status = fat_find_free_cluster(&new_cluster);
            if (status != FAT_OK) {
                return status;
            }
            status = fat_set_cluster_value(new_cluster, 0xFFFF);
            if (status != FAT_OK) {
                return status;
            }
            status = fat_set_cluster_value(cluster, new_cluster);
            if (status != FAT_OK) {
                fat_set_cluster_value(new_cluster, 0);
                return status;
            }
            cluster = new_cluster;
        } else if (offset_in_cluster == 0 &&
                   entry.file_size != 0 &&
                   (entry.file_size % (unsigned long)cluster_bytes) == 0) {
            status = fat_next_cluster(cluster, &next_cluster);
            if (status == FAT_OK && !fat_cluster_is_eof(next_cluster)) {
                cluster = next_cluster;
            } else if (status != FAT_OK) {
                return status;
            } else {
                status = fat_find_free_cluster(&new_cluster);
                if (status != FAT_OK) {
                    return status;
                }
                status = fat_set_cluster_value(new_cluster, 0xFFFF);
                if (status != FAT_OK) {
                    return status;
                }
                status = fat_set_cluster_value(cluster, new_cluster);
                if (status != FAT_OK) {
                    fat_set_cluster_value(new_cluster, 0);
                    return status;
                }
                cluster = new_cluster;
            }
        }

        sector_idx = offset_in_cluster >> 9;
        sector_offset = offset_in_cluster & 0x01FFU;
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);

        if (sector_offset != 0) {
            fat_work_status = block_device_read(cluster_sector + sector_idx, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
        } else {
            for (i = 0; i < 512U; i++) {
                fat_buffer[i] = 0;
            }
        }

        copy_count = length - data_idx;
        if (copy_count > 512U - sector_offset) {
            copy_count = 512U - sector_offset;
        }
        for (i = 0; i < copy_count; i++) {
            fat_buffer[sector_offset + i] = data[data_idx + i];
        }

        fat_work_status = block_device_write(cluster_sector + sector_idx, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        data_idx += copy_count;
        offset_in_cluster += copy_count;
        if (offset_in_cluster >= cluster_bytes) {
            offset_in_cluster = 0;
        }
    }

    return fat_update_file_entry(entry_lba,
                                 entry_offset,
                                 entry.start_cluster,
                                 entry.file_size + (unsigned long)length);
}
