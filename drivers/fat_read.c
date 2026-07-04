#include "fat_read.h"
#include "block_device.h"
#include <string.h>

#if defined(_Z80)
#define FAT_BOOT_SECTOR_BUFFER_ADDR 0x8300U
#define FAT_WORK_BUFFER_ADDR        0x8500U
#define FAT_STATE_ADDR              0x8720U
#define boot_sector ((unsigned char*)(unsigned int)FAT_BOOT_SECTOR_BUFFER_ADDR)
#define fat_buffer  ((unsigned char*)(unsigned int)FAT_WORK_BUFFER_ADDR)

typedef struct {
    fat_params_t fat_params;
    unsigned int fat_work_dir_sector;
    unsigned int fat_work_dir_entries_per_sector;
    unsigned int fat_work_entry_idx;
    unsigned int fat_work_root_sectors;
    unsigned char* fat_work_dir_entry_ptr;
    block_device_status_t fat_work_status;
    unsigned int fat_volume_lba;
#if defined(_Z80)
    fat_diag_t fat_diag;
#endif
} fat_runtime_state_t;

static fat_runtime_state_t* fat_state_ptr(void) {
    return (fat_runtime_state_t*)(unsigned int)FAT_STATE_ADDR;
}

#define fat_params fat_state_ptr()->fat_params
#define fat_work_dir_sector fat_state_ptr()->fat_work_dir_sector
#define fat_work_dir_entries_per_sector fat_state_ptr()->fat_work_dir_entries_per_sector
#define fat_work_entry_idx fat_state_ptr()->fat_work_entry_idx
#define fat_work_root_sectors fat_state_ptr()->fat_work_root_sectors
#define fat_work_dir_entry_ptr fat_state_ptr()->fat_work_dir_entry_ptr
#define fat_work_status fat_state_ptr()->fat_work_status
#define fat_volume_lba fat_state_ptr()->fat_volume_lba
#if defined(_Z80)
#define fat_diag fat_state_ptr()->fat_diag
#endif
#else
static unsigned char boot_sector[512];
static unsigned char fat_buffer[512];
static fat_params_t fat_params;
static unsigned int fat_work_dir_sector;
static unsigned int fat_work_dir_entries_per_sector;
static unsigned int fat_work_entry_idx;
static unsigned int fat_work_root_sectors;
static unsigned char* fat_work_dir_entry_ptr;
static block_device_status_t fat_work_status;
static unsigned int fat_volume_lba;
#endif

#if defined(_Z80)
void fat_get_diag(fat_diag_t* diag) {
    if (diag == 0) {
        return;
    }

    memcpy(diag, &fat_diag, sizeof(fat_diag_t));
}
#endif

static fat_status_t fat_status_from_block_status(block_device_status_t status) {
    switch (status) {
        case BD_OK:
            return FAT_OK;
        case BD_ERR_MEDIA:
            return FAT_ERR_MEDIA;
        case BD_ERR_TIMEOUT:
            return FAT_ERR_READ;
        case BD_ERR_IO:
        default:
            return FAT_ERR_READ;
    }
}

static unsigned int read_u16_le(const unsigned char* buf) {
    return (unsigned int)buf[0] | ((unsigned int)buf[1] << 8);
}

static unsigned long read_u32_le(const unsigned char* buf) {
    return (unsigned long)buf[0] |
           ((unsigned long)buf[1] << 8) |
           ((unsigned long)buf[2] << 16) |
           ((unsigned long)buf[3] << 24);
}

static int is_lfn_entry(unsigned char attr) {
    return (attr & 0x0F) == 0x0F;
}

static int is_valid_dirent(unsigned char attr) {
    return (attr & 0x08) == 0 && (attr & 0x80) == 0;
}

static int is_deleted(unsigned char first_char) {
    return first_char == 0xE5;
}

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

static void fat_8_3_to_str(const unsigned char* entry, char* name) {
    unsigned int i, j;
    unsigned char c;

    j = 0;
    for (i = 0; i < 8; i++) {
        c = entry[i];
        if (c == 0x20) {
            break;
        }
        if (j < FAT_MAX_FILENAME - 1) {
            name[j++] = c;
        }
    }

    if (entry[8] != 0x20) {
        if (j < FAT_MAX_FILENAME - 1) {
            name[j++] = '.';
        }
        for (i = 0; i < 3; i++) {
            c = entry[8 + i];
            if (c == 0x20) {
                break;
            }
            if (j < FAT_MAX_FILENAME - 1) {
                name[j++] = c;
            }
        }
    }

    name[j] = '\0';
}

#if defined(_Z80)
static unsigned char fat_is_valid_cluster_size(unsigned char sectors_per_cluster) {
    switch (sectors_per_cluster) {
        case 1:
        case 2:
        case 4:
        case 8:
        case 16:
        case 32:
        case 64:
        case 128:
            return 1;
        default:
            return 0;
    }
}

static unsigned char fat_partition_type_supported(unsigned char partition_type) {
    switch (partition_type) {
        case 0x01: /* FAT12 */
        case 0x04: /* FAT16 <32MB */
        case 0x06: /* FAT16 */
        case 0x0E: /* FAT16 LBA */
            return 1;
        default:
            return 0;
    }
}

static unsigned char fat_bpb_is_supported(const unsigned char* sector) {
    unsigned char jump0 = sector[0];
    unsigned char jump1 = sector[1];
    unsigned char media = sector[21];
    unsigned int bytes_per_sector = read_u16_le(&sector[11]);
    unsigned char sectors_per_cluster = sector[13];
    unsigned int reserved_sectors = read_u16_le(&sector[14]);
    unsigned char num_fats = sector[16];
    unsigned int total_sectors_16 = read_u16_le(&sector[19]);
    unsigned long total_sectors_32 = read_u32_le(&sector[32]);
    unsigned int sectors_per_fat = read_u16_le(&sector[22]);
    unsigned int root_entries = read_u16_le(&sector[17]);
    unsigned char boot_sig = sector[38];

    if (jump0 != 0xE9 && !(jump0 == 0xEB && jump1 <= 0x7F)) {
        return 0;
    }

    if (bytes_per_sector != 512) {
        return 0;
    }
    if (!fat_is_valid_cluster_size(sectors_per_cluster)) {
        return 0;
    }
    if (reserved_sectors == 0 || num_fats == 0) {
        return 0;
    }
    if (total_sectors_16 == 0 && total_sectors_32 == 0) {
        return 0;
    }
    if (media != 0xF8 && media != 0xF0) {
        return 0;
    }
    if (boot_sig != 0x29) {
        return 0;
    }
    if (sector[54] != 'F' || sector[55] != 'A' || sector[56] != 'T') {
        return 0;
    }

    /* Current directory walker expects FAT12/16 style fixed root directory. */
    if (root_entries == 0 || sectors_per_fat == 0) {
        return 0;
    }

    return 1;
}
#endif

fat_status_t fat_init(void) {
#if defined(_Z80)
    unsigned char partition_idx;
    unsigned char found_partition = 0;
    memset(&fat_diag, 0, sizeof(fat_diag_t));
    fat_diag.last_status = FAT_ERR_FORMAT;
#endif

    fat_params.valid = 0;
    fat_volume_lba = 0;

    fat_work_status = block_device_read(0, boot_sector);
    if (fat_work_status != BD_OK) {
#if defined(_Z80)
        fat_diag.last_status = fat_status_from_block_status(fat_work_status);
#endif
        return fat_status_from_block_status(fat_work_status);
    }

    if (boot_sector[510] != 0x55 || boot_sector[511] != 0xAA) {
#if defined(_Z80)
        fat_diag.last_status = FAT_ERR_FORMAT;
#endif
        return FAT_ERR_FORMAT;
    }

#if defined(_Z80)
    fat_diag.source = 1;
#endif

#if defined(_Z80)
    if (!fat_bpb_is_supported(boot_sector)) {
        for (partition_idx = 0; partition_idx < 4; partition_idx++) {
            unsigned int part_entry = 446U + ((unsigned int)partition_idx * 16U);
            unsigned char partition_type = boot_sector[part_entry + 4];
            unsigned long partition_lba = read_u32_le(&boot_sector[part_entry + 8]);

            if (!fat_partition_type_supported(partition_type) || partition_lba == 0 || partition_lba > 0xFFFFUL) {
                continue;
            }

            fat_diag.partition_type = partition_type;
            fat_diag.partition_lba = (unsigned int)partition_lba;

            fat_work_status = block_device_read((unsigned int)partition_lba, boot_sector);
            if (fat_work_status != BD_OK) {
                fat_diag.last_status = fat_status_from_block_status(fat_work_status);
                return fat_status_from_block_status(fat_work_status);
            }

            if (boot_sector[510] != 0x55 || boot_sector[511] != 0xAA) {
                continue;
            }

            if (!fat_bpb_is_supported(boot_sector)) {
                continue;
            }

            fat_volume_lba = (unsigned int)partition_lba;
            fat_diag.source = 2;
            found_partition = 1;
            break;
        }

        if (!found_partition) {
            fat_diag.last_status = FAT_ERR_FORMAT;
            return FAT_ERR_FORMAT;
        }
    }
#endif

    fat_params.bytes_per_sector = read_u16_le(&boot_sector[11]);
    fat_params.sectors_per_cluster = boot_sector[13];
    fat_params.reserved_sectors = read_u16_le(&boot_sector[14]);
    fat_params.num_fats = boot_sector[16];
    fat_params.root_entries = read_u16_le(&boot_sector[17]);
    fat_params.sectors_per_fat = read_u16_le(&boot_sector[22]);

#if defined(_Z80)
    if (!fat_bpb_is_supported(boot_sector)) {
        fat_diag.last_status = FAT_ERR_FORMAT;
        return FAT_ERR_FORMAT;
    }
#else
    if (fat_params.bytes_per_sector != 512 ||
        fat_params.sectors_per_cluster == 0 ||
        fat_params.num_fats == 0) {
        return FAT_ERR_FORMAT;
    }
#endif

    fat_params.root_sector = fat_volume_lba + fat_params.reserved_sectors + 
                             (fat_params.num_fats * fat_params.sectors_per_fat);
    
    fat_params.data_sector = fat_params.root_sector + 
                             ((fat_params.root_entries * 32 + 511) / 512);

#if defined(_Z80)
    fat_diag.valid = 1;
    fat_diag.partition_lba = fat_volume_lba;
    fat_diag.sectors_per_cluster = fat_params.sectors_per_cluster;
    fat_diag.num_fats = fat_params.num_fats;
    fat_diag.reserved_sectors = fat_params.reserved_sectors;
    fat_diag.sectors_per_fat = fat_params.sectors_per_fat;
    fat_diag.root_entries = fat_params.root_entries;
    fat_diag.root_sector = fat_params.root_sector;
    fat_diag.data_sector = fat_params.data_sector;
    fat_diag.last_status = FAT_OK;
#endif

    fat_params.valid = 1;
    return FAT_OK;
}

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
    root_sectors = (fat_params.root_entries * 32 + 511) / 512;

    for (dir_sector = 0; dir_sector < root_sectors; dir_sector++) {
        fat_work_status = block_device_read(fat_params.root_sector + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < dir_entries_per_sector; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx * 32];

            if (dir_entry_ptr[0] == 0x00) {
                break;
            }

            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }

            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }

            fat_8_3_to_str(dir_entry_ptr, entry->filename);

            if (strcmp(entry->filename, filename) == 0) {
                entry->file_size = read_u32_le(&dir_entry_ptr[28]);
                entry->start_cluster = read_u16_le(&dir_entry_ptr[26]);
                entry->is_dir = (dir_entry_ptr[11] & 0x10) != 0;
                entry->is_valid = 1;
                return FAT_OK;
            }
        }
    }

    return FAT_ERR_NOTFOUND;
}

fat_status_t fat_list_files(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count) {
    unsigned int dir_sector;
    unsigned int dir_entries_per_sector;
    unsigned int entry_idx;
    unsigned int root_sectors;
    unsigned int file_count;
    unsigned char* dir_entry_ptr;

    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
    }

    file_count = 0;
    dir_entries_per_sector = 512 / 32;
    root_sectors = (fat_params.root_entries * 32 + 511) / 512;

    for (dir_sector = 0; dir_sector < root_sectors && file_count < max_entries; dir_sector++) {
        fat_work_status = block_device_read(fat_params.root_sector + dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (entry_idx = 0; entry_idx < dir_entries_per_sector && file_count < max_entries; entry_idx++) {
            dir_entry_ptr = &fat_buffer[entry_idx * 32];

            if (dir_entry_ptr[0] == 0x00) {
                break;
            }

            if (is_deleted(dir_entry_ptr[0]) || is_lfn_entry(dir_entry_ptr[11])) {
                continue;
            }

            if (!is_valid_dirent(dir_entry_ptr[11])) {
                continue;
            }

            fat_8_3_to_str(dir_entry_ptr, entries[file_count].filename);
            entries[file_count].file_size = read_u32_le(&dir_entry_ptr[28]);
            entries[file_count].start_cluster = read_u16_le(&dir_entry_ptr[26]);
            entries[file_count].is_dir = (dir_entry_ptr[11] & 0x10) != 0;
            entries[file_count].is_valid = 1;
            
            file_count++;
        }
    }

    *count = file_count;
    return FAT_OK;
}

fat_status_t fat_get_volume_label(char* label, unsigned int max_len) {
    if (!fat_params.valid || label == 0 || max_len == 0) {
        return FAT_ERR_FORMAT;
    }

    label[0] = '\0';
    fat_work_dir_entries_per_sector = 512 / 32;
    fat_work_root_sectors = (fat_params.root_entries * 32 + 511) / 512;

    for (fat_work_dir_sector = 0; fat_work_dir_sector < fat_work_root_sectors; fat_work_dir_sector++) {
        fat_work_status = block_device_read(fat_params.root_sector + fat_work_dir_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        for (fat_work_entry_idx = 0; fat_work_entry_idx < fat_work_dir_entries_per_sector; fat_work_entry_idx++) {
            fat_work_dir_entry_ptr = &fat_buffer[fat_work_entry_idx * 32];

            if (fat_work_dir_entry_ptr[0] == 0x00) {
                break;
            }

            if (is_deleted(fat_work_dir_entry_ptr[0]) || is_lfn_entry(fat_work_dir_entry_ptr[11])) {
                continue;
            }

#if defined(_Z80)
            {
                unsigned char attr = fat_work_dir_entry_ptr[11];
                if ((attr & 0x08) != 0 && (attr & 0x10) == 0) {
                    if (fat_label_field_has_text(fat_work_dir_entry_ptr)) {
                        fat_copy_label_field(fat_work_dir_entry_ptr, label, max_len);
                        return FAT_OK;
                    }
                }
            }
#else
            if ((fat_work_dir_entry_ptr[11] & 0x08) != 0 && (fat_work_dir_entry_ptr[11] & 0x10) == 0) {
                if (fat_label_field_has_text(fat_work_dir_entry_ptr)) {
                    fat_copy_label_field(fat_work_dir_entry_ptr, label, max_len);
                    return FAT_OK;
                }
            }
#endif
        }
    }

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

fat_status_t fat_read_file(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int* bytes_read) {
    unsigned int cluster;
    unsigned int cluster_sector;
    unsigned int fat_sector;
    unsigned int fat_offset;
    unsigned long bytes_to_read;
    unsigned int clusters_to_skip;
    unsigned int bytes_in_cluster;

    if (!fat_params.valid || !entry->is_valid) {
        return FAT_ERR_FORMAT;
    }

    *bytes_read = 0;
    cluster = entry->start_cluster;
    bytes_in_cluster = fat_params.sectors_per_cluster * 512;
    clusters_to_skip = offset / bytes_in_cluster;

    if (offset >= entry->file_size) {
        return FAT_OK;
    }

    while (clusters_to_skip > 0 && cluster != 0xFFF && cluster != 0xFFFF) {
        fat_sector = fat_volume_lba + fat_params.reserved_sectors + (cluster / 256);
        fat_offset = (cluster % 256) * 2;

        fat_work_status = block_device_read(fat_sector, fat_buffer);
        if (fat_work_status != BD_OK) {
            return fat_status_from_block_status(fat_work_status);
        }

        cluster = read_u16_le(&fat_buffer[fat_offset]);
        clusters_to_skip--;
    }

    if (cluster == 0 || cluster == 0xFFF || cluster == 0xFFFF) {
        return FAT_OK;
    }

    bytes_to_read = entry->file_size - offset;
    if (bytes_to_read > 512) {
        bytes_to_read = 512;
    }

    cluster_sector = fat_params.data_sector + ((cluster - 2) * fat_params.sectors_per_cluster);

    fat_work_status = block_device_read(cluster_sector, buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }

    *bytes_read = (unsigned int)bytes_to_read;
    return FAT_OK;
}