#include "fat_internal.h"
static unsigned char fat_name_equals(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (fat_upper_char(*a) != fat_upper_char(*b)) {
            return 0;
        }
        a++;
        b++;
    }

    return (unsigned char)(*a == '\0' && *b == '\0');
}


/* Legacy root/single-directory lookup. ROM links this module; normal OS/apps
 * use fat_find_path/fat_find_in_location without carrying these scan loops. */
fat_status_t fat_find_file(const char* filename, fat_dirent_t* entry) {
    unsigned int dir_sector;
    unsigned int dir_entries_per_sector;
    unsigned int entry_idx;
    unsigned int root_sectors;
    unsigned char* dir_entry_ptr;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }

    entry->is_valid = 0;
    dir_entries_per_sector = 512 / 32;
    root_sectors = (fat_params.root_entries + 15) >> 4;

    for (dir_sector = 0; dir_sector < root_sectors; dir_sector++) {
        fat_work_status = block_device_read(fat_params.root_sector + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < dir_entries_per_sector; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx << 5];

            if (dir_entry_ptr[0] == 0x00) {
                return FAT_ERR_NOTFOUND; /* Terminates the directory, not just its sector. */
            }

            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }

            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }

            fat_8_3_to_str(dir_entry_ptr, entry->filename);

            if (fat_name_equals(entry->filename, filename)) {
                fat_fill_dirent(dir_entry_ptr, entry);
                return FAT_OK;
            }
        }
    }

    return FAT_ERR_NOTFOUND;
}

fat_status_t fat_find_file_in_dir(const char* dirname, const char* filename, fat_dirent_t* entry) {
    fat_dirent_t dir_entry;
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int entry_idx;
    unsigned char* dir_entry_ptr;
    fat_status_t status;
    unsigned int remaining = fat_params.cluster_count;

    status = fat_find_file(dirname, &dir_entry);
    if (status != FAT_OK) {
        return status;
    }
    if (!dir_entry.is_dir || dir_entry.start_cluster < 2) {
        return FAT_ERR_NOTFOUND;
    }

    entry->is_valid = 0;
    cluster = dir_entry.start_cluster;

    while (!fat_cluster_is_eof(cluster)) {
        if (!remaining-- || cluster - 2 >= fat_params.cluster_count) return FAT_ERR_FORMAT;
        cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);

        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            fat_work_status = block_device_read(cluster_sector + sector_idx, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }

            for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
                dir_entry_ptr = &fat_buffer[entry_idx << 5];

                if (dir_entry_ptr[0] == 0x00) {
                    return FAT_ERR_NOTFOUND;
                }

                if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                    continue;
                }

                if (!is_valid_dirent(dir_entry_ptr[11])) {
                    continue;
                }

                fat_8_3_to_str(dir_entry_ptr, entry->filename);
                if (fat_name_equals(entry->filename, filename)) {
                    fat_fill_dirent(dir_entry_ptr, entry);
                    return FAT_OK;
                }
            }
        }

        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    return FAT_ERR_NOTFOUND;
}
