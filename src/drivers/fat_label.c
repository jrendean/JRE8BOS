#include "fat_internal.h"

static unsigned char fat_label_is_valid_char(char c) {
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

static unsigned char fat_format_volume_label(const char* label, unsigned char* out) {
    unsigned int i;

    if (label == 0 || label[0] == '\0' || label[0] == '.') {
        return 0;
    }
    for (i = 0; i < 11; i++) {
        out[i] = ' ';
    }
    for (i = 0; label[i] != '\0'; i++) {
        if (i >= 11 || label[i] == '.' || label[i] == '/' ||
            label[i] == '\\' || label[i] == ':') {
            return 0;
        }
        if (!fat_label_is_valid_char(label[i])) {
            return 0;
        }
        out[i] = (unsigned char)fat_upper_char(label[i]);
    }

    return (unsigned char)(i != 0);
}

static fat_status_t fat_write_boot_label(const unsigned char* raw_label) {
    unsigned int offset;
    unsigned int i;

    fat_work_status = block_device_read(fat_volume_lba, boot_sector);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    offset = fat_params.root_entries == 0 ? 71 : 43;
    for (i = 0; i < 11; i++) {
        boot_sector[offset + i] = raw_label[i];
    }

    fat_work_status = block_device_write(fat_volume_lba, boot_sector);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    return FAT_OK;
}

static fat_status_t fat_write_root_label(const unsigned char* raw_label) {
    unsigned int root_sectors;
    unsigned int dir_sector;
    unsigned int entry_idx;
    unsigned char* dir_entry_ptr;
    unsigned int free_lba = 0xFFFF;
    unsigned int free_offset = 0;

    root_sectors = (fat_params.root_entries * 32 + 511) / 512;
    for (dir_sector = 0; dir_sector < root_sectors; dir_sector++) {
        fat_work_status = block_device_read(fat_params.root_sector + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < 512 / 32; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx * 32];
            if ((dir_entry_ptr[0] == 0x00 || is_deleted(dir_entry_ptr[0])) &&
                free_lba == 0xFFFF) {
                free_lba = fat_params.root_sector + dir_sector;
                free_offset = entry_idx * 32;
            }
            if (dir_entry_ptr[0] == 0x00) {
                break;
            }
            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }
            if ((dir_entry_ptr[11] & FAT_ATTR_VOLUME) != 0 &&
                (dir_entry_ptr[11] & FAT_ATTR_DIRECTORY) == 0) {
                fat_fill_raw_entry(dir_entry_ptr, raw_label, FAT_ATTR_VOLUME, 0, 0);
                fat_work_status = block_device_write(fat_params.root_sector + dir_sector, fat_buffer);
                if (fat_work_status != BD_OK) {
                    return fat_status_from_block_status(fat_work_status);
                }
                return FAT_OK;
            }
        }
    }

    if (free_lba == 0xFFFF) {
        return FAT_ERR_FORMAT;
    }
    fat_work_status = block_device_read(free_lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }
    fat_fill_raw_entry(&fat_buffer[free_offset], raw_label, FAT_ATTR_VOLUME, 0, 0);
    fat_work_status = block_device_write(free_lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    return FAT_OK;
}

fat_status_t fat_set_volume_label(const char* label) {
    fat_status_t status;
    unsigned char raw_label[11];

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }
    if (!fat_format_volume_label(label, raw_label)) {
        return FAT_ERR_NOTFOUND;
    }

    if (fat_params.root_entries == 0) {
        return fat_write_boot_label(raw_label);
    }

    status = fat_write_root_label(raw_label);
    if (status != FAT_OK) {
        return status;
    }
    return fat_write_boot_label(raw_label);
}
