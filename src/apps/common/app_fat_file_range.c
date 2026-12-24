#include "app_common.h"
#include "app_fat_write.h"
#include "app_fat_prepare.h"

/* Optional app-linked FAT_FILE_STREAM service. The original is read through
 * the resident handle, whose FAT workspace is separate from this writer.
 * Sequential source requests preserve all bytes outside the supplied patch. */
typedef struct {
    unsigned char handle;
    unsigned int size, at, length;
    const unsigned char* data;
    fat_cancel_fn cancel;
} range_source;

static fat_status_t range_read(void* context, unsigned int offset,
    unsigned char* out, unsigned int length) {
    range_source* s = (range_source*)context;
    unsigned int old_count = 0, count, i, at;
    fat_status_t status;
    if (s->cancel && s->cancel()) return FAT_ERR_CANCELLED;
    if (offset < s->size) {
        old_count = s->size - offset;
        if (old_count > length) old_count = length;
        status = app_file_read(s->handle, out, old_count, &count);
        if (status != FAT_OK) return status;
        if (count != old_count) return FAT_ERR_READ;
    }
    for (i = 0; i < length; ++i) {
        at = offset + i;
        if (at >= s->at && at - s->at < s->length) out[i] = s->data[at - s->at];
    }
    return FAT_OK;
}

fat_status_t app_fat_write_file_at(const char* path, unsigned int offset,
    const unsigned char* data, unsigned int length, fat_cancel_fn cancel) {
    char resolved[OS_PATH_MAX];
    fat_dirent_t entry;
    range_source source;
    fat_status_t status;
    unsigned int size;
    if (!data || !app_path_resolve(path, resolved, sizeof(resolved), 1)) return FAT_ERR_NOTFOUND;
    status = app_fat_prepare();
    if (status != FAT_OK) return status;
    status = fat_find_path(resolved, &entry);
    if (status != FAT_OK) return status;
    if (entry.is_dir || (entry.attributes & (FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN | FAT_ATTR_SYSTEM)) ||
        entry.file_size > 65535UL || offset > entry.file_size ||
        (unsigned long)offset + length > 65535UL) return FAT_ERR_DENIED;
    if (!length) return FAT_OK;
    source.size = (unsigned int)entry.file_size;
    source.at = offset; source.length = length; source.data = data; source.cancel = cancel;
    size = offset + length;
    if (size < source.size) size = source.size;
    status = app_file_open_read(path, &source.handle);
    if (status != FAT_OK) return status;
    status = fat_write_file_replace_source_path(resolved, range_read, &source, size);
    app_file_close(source.handle);
    app_fat_invalidate_media_cache();
    return status;
}
