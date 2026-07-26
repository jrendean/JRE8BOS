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

            fat_fill_raw_entry(dir_entry_ptr,
                               raw_name,
                               FAT_ATTR_ARCHIVE,
                               start_cluster,
                               file_size);

            fat_work_status = block_device_write(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            return FAT_OK;
        }
    }

    return FAT_ERR_FORMAT;
}

static fat_status_t fat_create_file_entry_root(const char* filename,
                                               unsigned int start_cluster,
                                               unsigned long file_size) {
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
    return fat_create_file_entry_at_lba(fat_params.root_sector,
                                        root_sectors,
                                        raw_name,
                                        start_cluster,
                                        file_size);
}

static fat_status_t fat_create_file_entry_in_dir(const char* dirname,
                                                 const char* filename,
                                                 unsigned int start_cluster,
                                                 unsigned long file_size) {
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
            status = fat_create_file_entry_at_lba(cluster_sector + sector_idx,
                                                  1,
                                                  raw_name,
                                                  start_cluster,
                                                  file_size);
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

static fat_status_t fat_create_file_entry_path(const char* path,
                                               unsigned int start_cluster,
                                               unsigned long file_size) {
    const char* sep;
    char dirname[FAT_MAX_FILENAME];
    char filename[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    sep = fat_path_separator(path);
    if (sep == 0) {
        return fat_create_file_entry_root(path, start_cluster, file_size);
    }

    if (fat_path_separator(sep + 1) != 0) {
        return FAT_ERR_NOTFOUND;
    }

    if (!fat_copy_path_part(dirname, sizeof(dirname), path, sep) ||
        !fat_copy_path_part(filename, sizeof(filename), sep + 1, 0)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_create_file_entry_in_dir(dirname, filename, start_cluster, file_size);
}

fat_status_t fat_copy_file_new_path(const char* src_path, const char* dst_path) {
    fat_dirent_t src_entry;
    fat_status_t status;
    unsigned int bytes_left;
    unsigned int offset = 0;
    unsigned int first_cluster = 0;
    unsigned int prev_cluster = 0;
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int read_count;
    unsigned int i;

    if (!fat_params.valid || src_path == 0 || dst_path == 0 ||
        src_path[0] == '\0' || dst_path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_path(src_path, &src_entry);
    if (status != FAT_OK) {
        return status;
    }
    if (src_entry.is_dir || src_entry.file_size > 0xFFFFUL) {
        return FAT_ERR_DENIED;
    }
    if (src_entry.file_size == 0) {
        return fat_create_file_entry_path(dst_path, 0, 0);
    }

    bytes_left = (unsigned int)src_entry.file_size;
    while (bytes_left > 0) {
        status = fat_find_free_cluster(&cluster);
        if (status != FAT_OK) {
            if (first_cluster != 0) {
                fat_free_cluster_chain(first_cluster);
            }
            return status;
        }

        status = fat_set_cluster_value(cluster, 0xFFFF);
        if (status != FAT_OK) {
            if (first_cluster != 0) {
                fat_free_cluster_chain(first_cluster);
            }
            return status;
        }
        if (prev_cluster != 0) {
            status = fat_set_cluster_value(prev_cluster, cluster);
            if (status != FAT_OK) {
                fat_set_cluster_value(cluster, 0);
                fat_free_cluster_chain(first_cluster);
                return status;
            }
        } else {
            first_cluster = cluster;
        }
        prev_cluster = cluster;

        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            read_count = bytes_left > 512U ? 512U : bytes_left;
            status = fat_read_file_bytes(&src_entry, offset, fat_buffer, read_count, &read_count);
            if (status != FAT_OK) {
                fat_free_cluster_chain(first_cluster);
                return status;
            }
            if (read_count == 0) {
                fat_free_cluster_chain(first_cluster);
                return FAT_ERR_FORMAT;
            }

            offset += read_count;
            bytes_left -= read_count;
            for (i = read_count; i < 512U; i++) {
                fat_buffer[i] = 0;
            }

            fat_work_status = block_device_write(cluster_sector + sector_idx, fat_buffer);
            if (fat_work_status != BD_OK) {
                fat_free_cluster_chain(first_cluster);
                return fat_status_from_block_status(fat_work_status);
            }
            if (bytes_left == 0) {
                break;
            }
        }
    }

    status = fat_create_file_entry_path(dst_path, first_cluster, src_entry.file_size);
    if (status != FAT_OK) {
        fat_free_cluster_chain(first_cluster);
    }
    return status;
}
