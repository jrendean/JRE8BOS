#include "fat_internal.h"

/* Mutation callers already resolved a validated short-name entry. Reload that
 * exact slot: fat_buffer may have been reused since lookup. Do not rescan and
 * silently retarget a different slot. Callers retain permission/commit policy.
 * Internal offsets come from fat_find_in_location (aligned, within a sector). */
fat_status_t fat_reload_entry(unsigned int lba, unsigned int offset,
                               const unsigned char* raw_name) {
    unsigned char* entry;
    fat_work_status = block_device_read(lba, fat_buffer);
    if (fat_work_status != BD_OK) {
        return fat_status_from_block_status(fat_work_status);
    }
    entry = &fat_buffer[offset];
    if (entry[0] == 0 || is_deleted(entry[0]) || is_lfn_entry(entry[11]) ||
        !is_valid_dirent(entry[11]) || !fat_raw_name_equals(entry, raw_name)) {
        return FAT_ERR_NOTFOUND;
    }
    return FAT_OK;
}
