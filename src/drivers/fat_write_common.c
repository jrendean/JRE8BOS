#include "fat_internal.h"
#include "fat_timestamp.h"

void fat_write_u16_le(unsigned char* buf, unsigned int value) {
    buf[0] = (unsigned char)value;
    buf[1] = (unsigned char)(value >> 8);
}

void fat_write_u32_le(unsigned char* buf, unsigned long value) {
    buf[0] = (unsigned char)value;
    buf[1] = (unsigned char)(value >> 8);
    buf[2] = (unsigned char)(value >> 16);
    buf[3] = (unsigned char)(value >> 24);
}

void fat_fill_raw_entry(unsigned char* dir_entry_ptr,
                        const unsigned char* raw_name,
                        unsigned char attributes,
                        unsigned int start_cluster,
                        unsigned long file_size) {
    unsigned int i;
    fat_timestamp_t timestamp;
    for (i = 0; i < 32; i++) {
        dir_entry_ptr[i] = 0;
    }
    for (i = 0; i < 11; i++) {
        dir_entry_ptr[i] = raw_name[i];
    }
    dir_entry_ptr[11] = attributes;
    fat_timestamp_get(&timestamp);
    fat_write_u16_le(&dir_entry_ptr[14], timestamp.time);
    fat_write_u16_le(&dir_entry_ptr[16], timestamp.date);
    fat_write_u16_le(&dir_entry_ptr[18], timestamp.date);
    fat_write_u16_le(&dir_entry_ptr[22], timestamp.time);
    fat_write_u16_le(&dir_entry_ptr[24], timestamp.date);
    fat_write_u16_le(&dir_entry_ptr[26], start_cluster);
    fat_write_u32_le(&dir_entry_ptr[28], file_size);
}

fat_status_t fat_set_cluster_value(unsigned int cluster, unsigned int value) {
    unsigned int fat_idx;
    unsigned int fat_sector;
    unsigned int fat_offset;

    if (cluster < 2 || cluster >= fat_params.cluster_count + 2) {
        return FAT_ERR_FORMAT;
    }

    for (fat_idx = 0; fat_idx < fat_params.num_fats; fat_idx++) {
        fat_sector = fat_volume_lba + fat_params.reserved_sectors +
                     (fat_idx * fat_params.sectors_per_fat) + (cluster >> 8);
        fat_offset = (cluster & 0x00FFU) << 1;
        fat_work_status = block_device_read(fat_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }
        fat_write_u16_le(&fat_buffer[fat_offset], value);
        fat_work_status = block_device_write(fat_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }
    }
    return FAT_OK;
}

fat_status_t fat_find_free_cluster(unsigned int* cluster) {
    unsigned int candidate;
    unsigned int fat_sector = 0xFFFF;
    unsigned int fat_offset;

    if (cluster == 0 || fat_params.cluster_count == 0) {
        return FAT_ERR_FORMAT;
    }

    for (candidate = 2; candidate < fat_params.cluster_count + 2; candidate++) {
        unsigned int next_sector = fat_volume_lba + fat_params.reserved_sectors + (candidate >> 8);
        if (next_sector != fat_sector) {
            fat_sector = next_sector;
            fat_work_status = block_device_read(fat_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
        }
        fat_offset = (candidate & 0x00FFU) << 1;
        if (read_u16_le(&fat_buffer[fat_offset]) == 0) {
            *cluster = candidate;
            return FAT_OK;
        }
    }
    return FAT_ERR_FORMAT;
}

fat_status_t fat_free_cluster_chain(unsigned int cluster) {
    fat_status_t status;
    unsigned int next_cluster;

    while (!fat_cluster_is_eof(cluster)) {
        if (cluster < 2 || cluster >= fat_params.cluster_count + 2) {
            return FAT_ERR_FORMAT;
        }
        status = fat_next_cluster(cluster, &next_cluster);
        if (status != FAT_OK) {
            return status;
        }
        status = fat_set_cluster_value(cluster, 0);
        if (status != FAT_OK) {
            return status;
        }
        if (!fat_cluster_is_eof(next_cluster) &&
            next_cluster >= fat_params.cluster_count + 2) {
            return FAT_OK;
        }
        cluster = next_cluster;
    }
    return FAT_OK;
}

static fat_status_t fat_zero_directory_cluster(unsigned int cluster) {
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int i;

    cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);
    for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
        for (i = 0; i < 512U; i++) {
            fat_buffer[i] = 0;
        }
        fat_work_status = block_device_write(cluster_sector + sector_idx, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }
    }
    return FAT_OK;
}

static fat_status_t fat_add_entry_at_lba(unsigned int lba,
                                         unsigned int sector_count,
                                         const unsigned char* raw_name,
                                         unsigned char attributes,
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
        for (entry_idx = 0; entry_idx < 512U / 32U; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx << 5];
            if (dir_entry_ptr[0] != 0x00 && !is_deleted(dir_entry_ptr[0])) {
                continue;
            }
            fat_fill_raw_entry(dir_entry_ptr, raw_name, attributes, start_cluster, file_size);
            fat_work_status = block_device_write(lba + dir_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
            return FAT_OK;
        }
    }
    return FAT_ERR_FORMAT;
}

fat_status_t fat_add_entry_to_location(unsigned char is_root,
                                       unsigned int dir_cluster,
                                       const unsigned char* raw_name,
                                       unsigned char attributes,
                                       unsigned int start_cluster,
                                       unsigned long file_size) {
    fat_status_t status;
    unsigned int root_sectors;
    unsigned int cluster;
    unsigned int prev_cluster = 0;
    unsigned int cluster_sector;
    unsigned int sector_idx;
    unsigned int new_cluster;
    unsigned int remaining = fat_params.cluster_count;

    if (!fat_params.valid || raw_name == 0) {
        return FAT_ERR_FORMAT;
    }

    if (is_root) {
        root_sectors = (fat_params.root_entries + 15U) >> 4;
        return fat_add_entry_at_lba(fat_params.root_sector,
                                    root_sectors,
                                    raw_name,
                                    attributes,
                                    start_cluster,
                                    file_size);
    }

    cluster = dir_cluster;
    while (!fat_cluster_is_eof(cluster)) {
        if (!remaining-- || cluster - 2 >= fat_params.cluster_count) return FAT_ERR_FORMAT;
        cluster_sector = fat_params.data_sector + ((cluster - 2U) * fat_params.sectors_per_cluster);
        for (sector_idx = 0; sector_idx < fat_params.sectors_per_cluster; sector_idx++) {
            status = fat_add_entry_at_lba(cluster_sector + sector_idx,
                                          1,
                                          raw_name,
                                          attributes,
                                          start_cluster,
                                          file_size);
            if (status != FAT_ERR_FORMAT) {
                return status;
            }
        }
        prev_cluster = cluster;
        status = fat_next_cluster(cluster, &cluster);
        if (status != FAT_OK) {
            return status;
        }
    }

    if (prev_cluster < 2) {
        return FAT_ERR_FORMAT;
    }
    status = fat_find_free_cluster(&new_cluster);
    if (status != FAT_OK) {
        return status;
    }
    status = fat_set_cluster_value(new_cluster, 0xFFFF);
    if (status != FAT_OK) {
        return status;
    }
    status = fat_zero_directory_cluster(new_cluster);
    if (status != FAT_OK) {
        fat_set_cluster_value(new_cluster, 0);
        return status;
    }
    status = fat_set_cluster_value(prev_cluster, new_cluster);
    if (status != FAT_OK) {
        fat_set_cluster_value(new_cluster, 0);
        return status;
    }
    cluster_sector = fat_params.data_sector + ((new_cluster - 2U) * fat_params.sectors_per_cluster);
    return fat_add_entry_at_lba(cluster_sector, 1, raw_name, attributes, start_cluster, file_size);
}
