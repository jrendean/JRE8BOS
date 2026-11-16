#include "fat_internal.h"
#include "os.h"

/* App-local copy owns mount scratch between fat_init() calls. The final mount
 * happens after the last source byte is written, before directory publication.
 * Keep fat_buffer separate: cluster allocation uses it while data is live. */
#define fat_copy_buffer boot_sector

static fat_status_t fat_create_file_entry_path(const char* path,
                                               unsigned int start_cluster,
                                               unsigned long file_size) {
    char filename[FAT_MAX_FILENAME];
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    unsigned char raw_name[11];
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
    status = fat_find_in_location(parent_is_root, parent_cluster, filename, 0, 0, 0);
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

fat_status_t fat_copy_stream_new_path(const char* dst_path, unsigned char handle) {
    fat_status_t status;
    unsigned long file_size = 0;
    unsigned int first_cluster = 0;
    unsigned int prev_cluster = 0;
    unsigned int cluster = 0;
    unsigned int cluster_sector = 0;
    unsigned int sector_idx = 0;
    unsigned int read_count;
    unsigned int i;

    if (!fat_params.valid || dst_path == 0 || dst_path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }

    while (1) {
        status = os->file_read(handle, fat_copy_buffer, 512U, &read_count);
        if (status != FAT_OK) {
            if (first_cluster != 0) {
                fat_free_cluster_chain(first_cluster);
            }
            return status;
        }
        if (read_count == 0) {
            break;
        }
        if (read_count > 512U || file_size + (unsigned long)read_count > 0xFFFFUL) {
            if (first_cluster != 0) {
                fat_free_cluster_chain(first_cluster);
            }
            return FAT_ERR_DENIED;
        }

        if (first_cluster == 0 || sector_idx >= fat_params.sectors_per_cluster) {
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
            sector_idx = 0;
            cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
        }

        for (i = read_count; i < 512U; i++) {
            fat_copy_buffer[i] = 0;
        }

        fat_work_status = block_device_write(cluster_sector + sector_idx, fat_copy_buffer);
        if (fat_work_status != BD_OK) {
            /* Releasing the chain performs I/O and overwrites fat_work_status. */
            status = fat_status_from_block_status(fat_work_status);
            fat_free_cluster_chain(first_cluster);
            return status;
        }
        sector_idx++;
        file_size += (unsigned long)read_count;
    }

    status = fat_init();
    if (status == FAT_OK) {
        status = fat_create_file_entry_path(dst_path, first_cluster, file_size);
    }
    if (status != FAT_OK && first_cluster != 0) {
        fat_free_cluster_chain(first_cluster);
    }
    return status;
}
