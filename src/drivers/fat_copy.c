#include "fat_internal.h"

static fat_status_t fat_create_file_entry_path(const char* path,
                                               unsigned int start_cluster,
                                               unsigned long file_size) {
    char filename[FAT_MAX_FILENAME];
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    unsigned char raw_name[11];
    fat_dirent_t existing;
    fat_status_t status;

    if (path == 0 || path[0] == '\0') {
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
    return fat_add_entry_to_location(parent_is_root,
                                     parent_cluster,
                                     raw_name,
                                     FAT_ATTR_ARCHIVE,
                                     start_cluster,
                                     file_size);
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
