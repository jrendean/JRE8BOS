#include "app_common.h"
#include "app_fat_write.h"
#include "block_device.h"

#define APP_RESOLVED_PATH_MAX OS_PATH_MAX

static char app_current_dir[FAT_MAX_FILENAME];
static char app_path_buffer[APP_RESOLVED_PATH_MAX];

static char app_upper_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }

    return c;
}

static const char* app_strip_current_drive(const char* path) {
    if (path[0] != '\0' && path[1] == ':' && app_upper_char(path[0]) == 'A') {
        return path + 2;
    }

    return path;
}

static unsigned char app_uses_supported_drive(const char* path) {
    return (unsigned char)(path[1] != ':' || app_upper_char(path[0]) == 'A');
}

static unsigned char app_path_has_separator(const char* path) {
    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            return 1;
        }
        path++;
    }

    return 0;
}

static unsigned char app_copy_path(char* dst, unsigned int max_len, const char* src) {
    unsigned int len = 0;

    if (max_len == 0) {
        return 0;
    }

    while (src[len] != '\0') {
        if (len >= max_len - 1) {
            dst[0] = '\0';
            return 0;
        }
        dst[len] = src[len];
        len++;
    }

    dst[len] = '\0';
    return 1;
}

static unsigned char app_join_path(char* dst, unsigned int max_len, const char* dir, const char* file) {
    unsigned int len = 0;

    if (max_len == 0) {
        return 0;
    }

    while (dir[len] != '\0') {
        if (len >= max_len - 1) {
            dst[0] = '\0';
            return 0;
        }
        dst[len] = dir[len];
        len++;
    }

    if (len > 0) {
        if (len >= max_len - 1) {
            dst[0] = '\0';
            return 0;
        }
        dst[len++] = '/';
    }

    while (*file != '\0') {
        if (len >= max_len - 1) {
            dst[0] = '\0';
            return 0;
        }
        dst[len++] = *file++;
    }

    dst[len] = '\0';
    return 1;
}

static unsigned char app_resolve_path(const char* path, char* resolved, unsigned int max_len) {
    if (path == 0 || !app_uses_supported_drive(path)) {
        return 0;
    }

    path = app_strip_current_drive(path);
    if (path[0] == '/' || path[0] == '\\') {
        path++;
        return app_copy_path(resolved, max_len, path);
    }

    if (path[0] == '\0' || (path[0] == '.' && path[1] == '\0')) {
        return app_copy_path(resolved, max_len, app_current_dir);
    }
    if (path[0] == '.' && path[1] == '.' && path[2] == '\0') {
        return app_copy_path(resolved, max_len, "");
    }

    if (app_current_dir[0] != '\0' && !app_path_has_separator(path)) {
        return app_join_path(resolved, max_len, app_current_dir, path);
    }

    return app_copy_path(resolved, max_len, path);
}

static fat_status_t app_fat_write_prepare(void) {
    app_getcwd(app_current_dir, sizeof(app_current_dir));
    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        return FAT_ERR_MEDIA;
    }
    if (block_device_init() != BD_OK) {
        return FAT_ERR_MEDIA;
    }
    return fat_init();
}

fat_status_t app_fat_write_file_new(const char* path, const unsigned char* data, unsigned int length) {
    fat_status_t status = app_fat_write_prepare();
    if (status != FAT_OK) {
        return status;
    }
    if (!app_resolve_path(path, app_path_buffer, sizeof(app_path_buffer))) {
        return FAT_ERR_NOTFOUND;
    }
    return fat_write_file_new_path(app_path_buffer, data, length);
}

fat_status_t app_fat_write_file_replace(const char* path, const unsigned char* data, unsigned int length) {
    fat_status_t status = app_fat_write_prepare();
    if (status != FAT_OK) {
        return status;
    }
    if (!app_resolve_path(path, app_path_buffer, sizeof(app_path_buffer))) {
        return FAT_ERR_NOTFOUND;
    }
    return fat_write_file_replace_path(app_path_buffer, data, length);
}

fat_status_t app_fat_append_file(const char* path, const unsigned char* data, unsigned int length) {
    fat_status_t status = app_fat_write_prepare();
    if (status != FAT_OK) {
        return status;
    }
    if (!app_resolve_path(path, app_path_buffer, sizeof(app_path_buffer))) {
        return FAT_ERR_NOTFOUND;
    }
    return fat_append_file_path(app_path_buffer, data, length);
}
