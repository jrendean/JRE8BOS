#include "sys_util.h"
/* Shared lexical normalization: no filesystem access, drive policy or case folding.
 * Output must not alias base/path. Dot-dot is clamped at the root. */
static unsigned char path_append_segment(char* out,
                                            unsigned int max_len,
                                            unsigned int* len,
                                            const char* start,
                                            const char* end) {
    if (start == end || (start[0] == '.' && start + 1 == end)) {
        return 1;
    }
    if (start[0] == '.' && start[1] == '.' && start + 2 == end) {
        while (*len > 0 && out[*len - 1] != '/') {
            (*len)--;
        }
        if (*len > 0 && out[*len - 1] == '/') {
            (*len)--;
        }
        out[*len] = '\0';
        return 1;
    }

    if (*len > 0) {
        if (*len >= max_len - 1) {
            out[0] = '\0';
            return 0;
        }
        out[(*len)++] = '/';
    }

    while (start < end) {
        if (*len >= max_len - 1) {
            out[0] = '\0';
            return 0;
        }
        out[(*len)++] = *start++;
    }
    out[*len] = '\0';
    return 1;
}

static unsigned char path_normalize_append(char* out,
                                              unsigned int max_len,
                                              unsigned int* len,
                                              const char* path) {
    const char* segment_start;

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
        if (!path_append_segment(out, max_len, len, segment_start, path)) {
            return 0;
        }
    }
    return 1;
}

unsigned char sys_path_normalize(char* out,
                                       unsigned int max_len,
                                       const char* base,
                                       const char* path) {
    unsigned int len = 0;

    if (max_len == 0) {
        return 0;
    }
    out[0] = '\0';
    if (base != 0 && base[0] != '\0' && !path_normalize_append(out, max_len, &len, base)) {
        return 0;
    }
    if (path != 0 && path[0] != '\0' && !path_normalize_append(out, max_len, &len, path)) {
        return 0;
    }
    out[len] = '\0';
    return 1;
}
