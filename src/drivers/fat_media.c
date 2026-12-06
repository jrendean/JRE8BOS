#include "fat_internal.h"

static void fat_copy_label_field(const unsigned char* src, char* dst, unsigned int max_len) {
    unsigned int end;
    unsigned int i;

    if (max_len == 0) {
        return;
    }

    end = 11;
    while (end > 0 && src[end - 1] == 0x20) {
        end--;
    }

    if (end >= max_len) {
        end = max_len - 1;
    }

    for (i = 0; i < end; i++) {
        dst[i] = (char)src[i];
    }
    dst[end] = '\0';
}

static unsigned char fat_label_field_has_text(const unsigned char* src) {
    unsigned int i;

    for (i = 0; i < 11; i++) {
        if (src[i] != 0x20 && src[i] != 0x00) {
            return 1;
        }
    }

    return 0;
}

fat_status_t fat_get_volume_label(char* label, unsigned int max_len) {
    unsigned int dir_sector;
    unsigned int entries_per_sector;
    unsigned int entry_idx;
    unsigned int root_sectors;
    unsigned char* dir_entry_ptr;

    if (!fat_params.valid || label == 0 || max_len == 0) {
        return FAT_ERR_FORMAT;
    }

    label[0] = '\0';
    entries_per_sector = 512 / 32;
    root_sectors = (fat_params.root_entries + 15) >> 4;

    for (dir_sector = 0; dir_sector < root_sectors; dir_sector++) {
        fat_work_status = block_device_read(fat_params.root_sector + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < entries_per_sector; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx << 5];

            if (dir_entry_ptr[0] == 0x00) {
                goto boot_label;
            }

            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }

            if ((dir_entry_ptr[11] & 0x08) != 0 && (dir_entry_ptr[11] & 0x10) == 0) {
                if (fat_label_field_has_text(dir_entry_ptr)) {
                    fat_copy_label_field(dir_entry_ptr, label, max_len);
                    return FAT_OK;
                }
            }
        }
    }

boot_label:
    if (fat_params.root_entries == 0) {
        if (fat_label_field_has_text(&boot_sector[71])) {
            fat_copy_label_field(&boot_sector[71], label, max_len);
            return FAT_OK;
        }
    } else {
        if (fat_label_field_has_text(&boot_sector[43])) {
            fat_copy_label_field(&boot_sector[43], label, max_len);
            return FAT_OK;
        }
    }

    return FAT_ERR_NOTFOUND;
}

static fat_status_t fat_count_free_clusters(unsigned int* free_clusters) {
    unsigned int candidate;
    unsigned int fat_sector = 0xFFFF;
    unsigned int fat_offset;
    unsigned int count = 0;

    if (free_clusters == 0 || fat_params.cluster_count == 0) {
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
            count++;
        }
    }

    *free_clusters = count;
    return FAT_OK;
}

fat_status_t fat_get_media_info(fat_media_info_t* info) {
    fat_status_t status;
    unsigned int free_clusters;

    if (!fat_params.valid || info == 0) {
        return FAT_ERR_FORMAT;
    }

    status = fat_count_free_clusters(&free_clusters);
    if (status != FAT_OK) {
        return status;
    }

    info->valid = fat_params.valid;
    info->fat_bits = 16;
    info->sectors_per_cluster = fat_params.sectors_per_cluster;
    info->num_fats = fat_params.num_fats;
    info->high_capacity = block_device_is_high_capacity();
    info->bytes_per_sector = fat_params.bytes_per_sector;
    info->reserved_sectors = fat_params.reserved_sectors;
    info->root_entries = fat_params.root_entries;
    info->sectors_per_fat = fat_params.sectors_per_fat;
    info->cluster_count = fat_params.cluster_count;
    info->free_clusters = free_clusters;
    info->volume_lba = fat_volume_lba;
    info->root_sector = fat_params.root_sector;
    info->data_sector = fat_params.data_sector;

    return FAT_OK;
}
