#include "fat_internal.h"

fat_status_t fat_create_file_zero_path(const char* path) {
    fat_dirent_t existing;
    fat_status_t status;
    unsigned char parent_is_root;
    unsigned int parent_cluster;
    unsigned char raw_name[11];
    char filename[FAT_MAX_FILENAME];

    if (path == 0 || path[0] == '\0') {
        return FAT_ERR_NOTFOUND;
    }
    if (!fat_params.valid) {
        return FAT_ERR_FORMAT;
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
                                     0,
                                     0);
}
