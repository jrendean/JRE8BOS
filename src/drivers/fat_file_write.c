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

static fat_status_t fat_write_file_new_at_lba(unsigned int lba,
                                              unsigned int sector_count,
                                              const unsigned char* raw_name,
                                              const unsigned char* data,
                                              unsigned int length) {
    fat_status_t status;
    unsigned int first_cluster = 0;

    status = fat_write_data_to_new_chain(data, length, &first_cluster);
    if (status != FAT_OK) {
        return status;
    }

    status = fat_create_file_entry_at_lba(lba, sector_count, raw_name, first_cluster, length);
    if (status != FAT_OK) {
        if (first_cluster >= 2) {
            fat_free_cluster_chain(first_cluster);
        }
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

static fat_status_t fat_find_entry_at_lba(unsigned int lba,
                                          unsigned int sector_count,
                                          const unsigned char* raw_name,
                                          fat_dirent_t* entry,
                                          unsigned int* entry_lba,
                                          unsigned int* entry_offset) {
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
            if (dir_entry_ptr[0] == 0x00) {
                return FAT_ERR_NOTFOUND;
            }
            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }
            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }
            if (!fat_raw_name_equals(dir_entry_ptr, raw_name)) {
                continue;
            }

            if (entry != 0) {
                fat_fill_dirent(dir_entry_ptr, entry);
            }
            if (entry_lba != 0) {
                *entry_lba = lba + dir_sector;
            }
            if (entry_offset != 0) {
                *entry_offset = entry_idx * 32;
            }
            return FAT_OK;
        }
    }

    return FAT_ERR_NOTFOUND;
}

static fat_status_t fat_find_entry_location_root(const char* filename,
                                                 fat_dirent_t* entry,
                                                 unsigned int* entry_lba,
                                                 unsigned int* entry_offset) {
    unsigned char raw_name[11];
    unsigned int root_sectors;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_8_3_name(filename, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }

    root_sectors = (fat_params.root_entries * 32 + 511) / 512;
    return fat_find_entry_at_lba(fat_params.root_sector,
                                 root_sectors,
                                 raw_name,
                                 entry,
                                 entry_lba,
                                 entry_offset);
}

static fat_status_t fat_find_entry_location_in_dir(const char* dirname,
                                                   const char* filename,
                                                   fat_dirent_t* entry,
                                                   unsigned int* entry_lba,
                                                   unsigned int* entry_offset) {
    fat_dirent_t dir_entry;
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

    cluster = dir_entry.start_cluster;
    while (!fat_cluster_is_eof(cluster)) {
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            status = fat_find_entry_at_lba(cluster_sector + sector_idx,
                                           1,
                                           raw_name,
                                           entry,
                                           entry_lba,
                                           entry_offset);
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

static fat_status_t fat_find_entry_location_path(const char* path,
                                                 fat_dirent_t* entry,
                                                 unsigned int* entry_lba,
                                                 unsigned int* entry_offset) {
    const char* sep;
    char dirname[FAT_MAX_FILENAME];
    char filename[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_find_entry_location_root(path, entry, entry_lba, entry_offset);
    }

    if (fat_path_separator(sep + 1) != 0) {
        return FAT_ERR_NOTFOUND;
    }

    if (!fat_copy_path_part(dirname, sizeof(dirname), path, sep) ||
        !fat_copy_path_part(filename, sizeof(filename), sep + 1, 0)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_find_entry_location_in_dir(dirname, filename, entry, entry_lba, entry_offset);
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

        sector_idx = offset_in_cluster / 512U;
        sector_offset = offset_in_cluster % 512U;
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
