#include "fat_internal.h"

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

static unsigned char fat_is_valid_name_char(char c) {
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
        return 1;
    }
    switch (c) {
        case '$': case '%': case '\'': case '-': case '_': case '@': case '~': case '`':
        case '!': case '(': case ')': case '{': case '}': case '^': case '#': case '&':
            return 1;
    }
    return 0;
}

unsigned char fat_format_8_3_name(const char* filename, unsigned char* out) {
    unsigned int i;
    unsigned int name_len = 0;
    unsigned int ext_len = 0;
    unsigned char in_ext = 0;
    char c;

    for (i = 0; i < 11; i++) {
        out[i] = ' ';
    }
    if (filename == 0 || filename[0] == '\0' || filename[0] == '.') {
        return 0;
    }

    while (*filename != '\0') {
        c = *filename++;
        if (c == '/' || c == '\\' || c == ':') {
            return 0;
        }
        if (c == '.') {
            if (in_ext || name_len == 0) {
                return 0;
            }
            in_ext = 1;
            continue;
        }
        if (!fat_is_valid_name_char(c)) {
            return 0;
        }
        c = fat_upper_char(c);
        if (!in_ext) {
            if (name_len >= 8) {
                return 0;
            }
            out[name_len++] = (unsigned char)c;
        } else {
            if (ext_len >= 3) {
                return 0;
            }
            out[8 + ext_len++] = (unsigned char)c;
        }
    }
    return (unsigned char)(name_len != 0);
}

unsigned char fat_raw_name_equals(const unsigned char* entry, const unsigned char* raw_name) {
    unsigned int i;
    for (i = 0; i < 11; i++) {
        if (entry[i] != raw_name[i]) {
            return 0;
        }
    }
    return 1;
}

void fat_fill_raw_entry(unsigned char* dir_entry_ptr,
                        const unsigned char* raw_name,
                        unsigned char attributes,
                        unsigned int start_cluster,
                        unsigned long file_size) {
    unsigned int i;
    for (i = 0; i < 32; i++) {
        dir_entry_ptr[i] = 0;
    }
    for (i = 0; i < 11; i++) {
        dir_entry_ptr[i] = raw_name[i];
    }
    dir_entry_ptr[11] = attributes;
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
                     (fat_idx * fat_params.sectors_per_fat) + (cluster / 256);
        fat_offset = (cluster % 256) * 2;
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
        unsigned int next_sector = fat_volume_lba + fat_params.reserved_sectors + (candidate / 256);
        if (next_sector != fat_sector) {
            fat_sector = next_sector;
            fat_work_status = block_device_read(fat_sector, fat_buffer);
            if (fat_work_status != BD_OK) {
                return fat_status_from_block_status(fat_work_status);
            }
        }
        fat_offset = (candidate % 256) * 2;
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
        status = fat_next_cluster(cluster, &next_cluster);
        if (status != FAT_OK) {
            return status;
        }
        status = fat_set_cluster_value(cluster, 0);
        if (status != FAT_OK) {
            return status;
        }
        cluster = next_cluster;
    }
    return FAT_OK;
}
