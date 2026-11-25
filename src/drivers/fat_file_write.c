#include "fat_internal.h"

#if defined(FAT_FILE_STREAM)
static fat_file_source_fn source_read;
static void* source_context;
#endif

fat_status_t fat_write_data_to_new_chain(const unsigned char* data,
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
    block_device_status_t failed_io;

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

#if defined(FAT_FILE_STREAM)
            if(source_read) {
                status=source_read(source_context,data_idx,fat_buffer,copy_count);
                if(status!=FAT_OK) {
                    fat_free_cluster_chain(*first_cluster); *first_cluster=0;
                    return status;
                }
            } else
#endif
            for (i = 0; i < copy_count; i++) {
                fat_buffer[i] = data[data_idx + i];
            }
            for (i = copy_count; i < 512U; i++) {
                fat_buffer[i] = 0;
            }

            fat_work_status = block_device_write(cluster_sector + sector_idx, fat_buffer);
            if (fat_work_status != BD_OK) {
                failed_io = fat_work_status;
                fat_free_cluster_chain(*first_cluster);
                *first_cluster = 0;
                return fat_status_from_block_status(failed_io);
            }

            data_idx += copy_count;
            if (data_idx >= length) {
                break;
            }
        }
    }

    return FAT_OK;
}

#if defined(FAT_FILE_STREAM)
fat_status_t fat_write_file_replace_source_path(const char* path,fat_file_source_fn read,
    void* context,unsigned int length) {
    fat_status_t status; unsigned char marker=0;
    if(!read) return FAT_ERR_NOTFOUND;
    source_read=read; source_context=context;
    status=fat_write_file_replace_path(path,&marker,length);
    source_read=0; source_context=0;
    return status;
}
#endif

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

fat_status_t fat_write_file_new_path(const char* path, const unsigned char* data, unsigned int length) {
    char filename[FAT_MAX_FILENAME];
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    unsigned char raw_name[11];
    fat_dirent_t existing;
    fat_status_t status;

    if (path == 0 || path[0] == '\0' || data == 0) {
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

    if (path == 0 || path[0] == '\0' || data == 0) {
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
