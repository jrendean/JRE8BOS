#include "app_common.h"
#include "app_path.h"

unsigned char app_path_is_current_drive(const char* path) {
    return (unsigned char)(path[1] != ':' ||
                           path[0] == 'A' || path[0] == 'a');
}

const char* app_path_strip_current_drive(const char* path) {
    if (path[0] != '\0' && path[1] == ':' &&
        (path[0] == 'A' || path[0] == 'a')) {
        return path + 2;
    }

    return path;
}

static unsigned char app_path_copy_segment(char* out,
                                           unsigned int out_max,
                                           unsigned int* len,
                                           const char* start,
                                           const char* end) {
    while (start < end) {
        if (*len >= out_max - 1) {
            out[0] = '\0';
            return 0;
        }
        out[(*len)++] = *start++;
    }

    return 1;
}

unsigned char app_path_normalize(const char* path, char* out, unsigned int out_max) {
    const char* segment_start;
    unsigned int len = 0;

    if (out_max == 0 || path == 0 || !app_path_is_current_drive(path)) {
        return 0;
    }

    path = app_path_strip_current_drive(path);
    out[0] = '\0';

    while (*path == '/' || *path == '\\') {
        path++;
    }

    while (*path != '\0') {
        while (*path == '/' || *path == '\\') {
            path++;
        }
        if (*path == '\0') {
            break;
        }

        segment_start = path;
        while (*path != '\0' && *path != '/' && *path != '\\') {
            path++;
        }

        if (segment_start[0] == '.' && path == segment_start + 1) {
            continue;
        }
        if (segment_start[0] == '.' && segment_start[1] == '.' &&
            path == segment_start + 2) {
            if (len > 0) {
                while (len > 0 && out[len - 1] != '/') {
                    len--;
                }
                if (len > 0 && out[len - 1] == '/') {
                    len--;
                }
            }
            out[len] = '\0';
            continue;
        }

        if (len > 0) {
            if (len >= out_max - 1) {
                out[0] = '\0';
                return 0;
            }
            out[len++] = '/';
        }
        if (!app_path_copy_segment(out, out_max, &len, segment_start, path)) {
            return 0;
        }
        out[len] = '\0';
    }

    return 1;
}

unsigned char app_path_join(char* dst,
                            unsigned int max_len,
                            const char* dir,
                            const char* file) {
    unsigned int len = 0;

    if (max_len == 0) {
        return 0;
    }

    if (dir[0] == '/' || dir[0] == '\\') {
        if (len >= max_len - 1) {
            dst[0] = '\0';
            return 0;
        }
        dst[len++] = dir[0];
        dir++;
    } else {
        while (*dir != '\0') {
            if (len >= max_len - 1) {
                dst[0] = '\0';
                return 0;
            }
            dst[len++] = *dir++;
        }

        if (len > 0) {
            if (len >= max_len - 1) {
                dst[0] = '\0';
                return 0;
            }
            dst[len++] = '/';
        }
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

unsigned char app_path_split_dir_pattern(const char* arg,
                                         char* dirname,
                                         unsigned int dirname_max,
                                         char* pattern,
                                         unsigned int pattern_max) {
    char normalized[OS_PATH_MAX];
    const char* path;
    const char* scan;
    const char* last_sep = 0;
    unsigned int len = 0;

    if (dirname_max == 0 || pattern_max == 0) {
        return 0;
    }

    dirname[0] = '\0';
    app_strcopy(pattern, "*", pattern_max);
    if (arg == 0 || arg[0] == '\0') {
        return 1;
    }
    if (!app_path_normalize(arg, normalized, sizeof(normalized))) {
        return 0;
    }

    path = normalized;
    scan = path;
    while (*scan != '\0') {
        if (*scan == '/' || *scan == '\\') {
            last_sep = scan;
        }
        scan++;
    }

    if (last_sep == 0) {
        if (!app_has_wildcard(path)) {
            if (app_strlen(path) >= dirname_max) {
                return 0;
            }
            app_strcopy(dirname, path, dirname_max);
            return 1;
        }
        if (app_strlen(path) >= pattern_max) {
            return 0;
        }
        app_strcopy(pattern, path, pattern_max);
        return 1;
    }

    if (last_sep == path) {
        if (dirname_max < 2) {
            return 0;
        }
        dirname[0] = *last_sep;
        dirname[1] = '\0';
    } else while (path < last_sep) {
        if (len >= dirname_max - 1) {
            dirname[0] = '\0';
            return 0;
        }
        dirname[len++] = *path++;
        dirname[len] = '\0';
    }
    if (app_strlen(last_sep + 1) >= pattern_max) {
        return 0;
    }
    app_strcopy(pattern, last_sep + 1, pattern_max);

    return (unsigned char)(pattern[0] != '\0');
}
