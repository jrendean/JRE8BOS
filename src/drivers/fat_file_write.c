#include "fat_internal.h"

static fat_status_t fat_write_data_to_new_chain(const unsigned char* data,
                                                unsigned int length,
                                                unsigned int* first_cluster) {
    fat_status_t status;
    unsigned int prev_cluster = 0;
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int data_idx = 0;
    unsigned int copy_count;
    unsigned int i;

    if (first_cluster == 0 || data == 0) {
        return FAT_ERR_NOTFOUND;
    }

    *first_cluster = 0;
    if (length == 0) {
        return FAT_OK;
    }

    while (data_idx < length) {
        status = fat_find_free_cluster(&cluster);
        if (status != FAT_OK) {
            if (*first_cluster >= 2) {
                fat_free_cluster_chain(*first_cluster);
            }
            return status;
        }

        status = fat_set_cluster_value(cluster, 0xFFFF);
        if (status != FAT_OK) {
            if (*first_cluster >= 2) {
                fat_free_cluster_chain(*first_cluster);
            }
            return status;
        }
        if (prev_cluster >= 2) {
            status = fat_set_cluster_value(prev_cluster, cluster);
            if (status != FAT_OK) {
                fat_set_cluster_value(cluster, 0);
                fat_free_cluster_chain(*first_cluster);
                return status;
            }
        } else {
            *first_cluster = cluster;
        }
        prev_cluster = cluster;

        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            copy_count = length - data_idx;
            if (copy_count > 512U) {
                copy_count = 512U;
            }

            for (i = 0; i < copy_count; i++) {
                fat_buffer[i] = data[data_idx + i];
            }
            for (i = copy_count; i < 512U; i++) {
                fat_buffer[i] = 0;
            }

            fat_work_status = block_device_write(cluster_sector + sector_idx, fat_buffer);
            if (fat_work_status != BD_OK) {
                fat_free_cluster_chain(*first_cluster);
                *first_cluster = 0;
                return fat_status_from_block_status(fat_work_status);
            }

            data_idx += copy_count;
            if (data_idx >= length) {
                break;
            }
        }
    }

    return FAT_OK;
}

static fat_status_t fat_write_file_new_in_location(unsigned char parent_is_root,
                                                   unsigned int parent_cluster,
                                                   const unsigned char* raw_name,
                                                   const unsigned char* data,
                                                   unsigned int length) {
    fat_status_t status;
    unsigned int first_cluster = 0;

    status = fat_write_data_to_new_chain(data, length, &first_cluster);
    if (status != FAT_OK) {
        return status;
    }

    status = fat_add_entry_to_location(parent_is_root,
                                       parent_cluster,
                                       raw_name,
                                       FAT_ATTR_ARCHIVE,
                                       first_cluster,
                                       length);
    if (status != FAT_OK && first_cluster >= 2) {
        fat_free_cluster_chain(first_cluster);
    }
    return status;
}

static fat_status_t fat_find_entry_location_path(const char* path,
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

static fat_status_t fat_update_file_entry(unsigned int entry_lba,
                                          unsigned int entry_offset,
                                          unsigned int start_cluster,
                                          unsigned long file_size) {
    fat_work_status = block_device_read(entry_lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    fat_write_u16_le(&fat_buffer[entry_offset + 26], start_cluster);
    fat_write_u32_le(&fat_buffer[entry_offset + 28], file_size);

    fat_work_status = block_device_write(entry_lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    return FAT_OK;
}

fat_status_t fat_write_file_new_path(const char* path, const unsigned char* data, unsigned int length) {
    char filename[FAT_MAX_FILENAME];
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    unsigned char raw_name[11];
    fat_dirent_t existing;
    fat_status_t status;

    if (path == 0 || path[0] == '\0' || data == 0 || length == 0) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_resolve_parent(path, &parent_is_root, &parent_cluster, filename, sizeof(filename));
    if (status != FAT_OK) {
        return status;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_find_in_location(parent_is_root, parent_cluster, filename, &existing, 0, 0);
    if (status == FAT_OK) {
        return FAT_ERR_EXISTS;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }
    return fat_write_file_new_in_location(parent_is_root, parent_cluster, raw_name, data, length);
}

fat_status_t fat_write_file_replace_path(const char* path, const unsigned char* data, unsigned int length) {
    fat_dirent_t entry;
    fat_status_t status;
    unsigned int entry_lba;
    unsigned int entry_offset;
    unsigned int old_cluster;
    unsigned int new_cluster = 0;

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
        (entry.attributes & (FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN | FAT_ATTR_SYSTEM)) != 0) {
        return FAT_ERR_DENIED;
    }

    old_cluster = entry.start_cluster;
    status = fat_write_data_to_new_chain(data, length, &new_cluster);
    if (status != FAT_OK) {
        return status;
    }

    status = fat_update_file_entry(entry_lba, entry_offset, new_cluster, length);
    if (status != FAT_OK) {
        if (new_cluster >= 2) {
            fat_free_cluster_chain(new_cluster);
        }
        return status;
    }
    if (old_cluster >= 2) {
        return fat_free_cluster_chain(old_cluster);
    }
    return FAT_OK;
}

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
