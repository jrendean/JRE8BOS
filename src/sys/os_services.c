#include "os.h"
#include "block_device.h"
#include "commands.h"
#include "console.h"
#include "fat_read.h"
#include "fs_workspace.h"
#include "memory_control.h"
#include "platform.h"
#include "sys_input.h"
#include "sys_util.h"
#include <string.h>

unsigned char os_transient_return_code;

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(push, "HIGHBSS")
#endif

typedef struct {
    fat_dirent_t entry;
    unsigned int offset;
    unsigned char valid;
} os_file_handle_t;
/* After open, reads need the entry's size/cluster/flags, never its filename.
 * Reuse those private bytes for a cursor without growing resident BSS.
 * memcpy avoids alignment and aliasing assumptions about the byte storage. */
typedef char file_cursor_fits[(sizeof(fat_read_cursor_t)<=FAT_MAX_FILENAME)?1:-1];

static os_file_handle_t os_file_handles[OS_MAX_FILE_HANDLES];
static unsigned char os_dir_open_valid;
static char os_current_dir[OS_PATH_MAX];
static char os_path_buffer[OS_PATH_MAX];

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif

#if defined(_6502)
static const os_memory_region_t os_memory_regions[] = {
    { "zp/runtime", 0x0000, 0x0019, OS_MEM_REGION_RESERVED },
    { "cpu stack", 0x0100, 0x01FF, OS_MEM_REGION_RESERVED },
    { "low workspace", 0x0200, 0x0FFF, OS_MEM_REGION_WORKSPACE },
    { "stage0", 0x1000, 0x1FFF, OS_MEM_REGION_RESERVED },
    { "reserved", 0x2000, 0x25FF, OS_MEM_REGION_RESERVED },
    { "workspace", 0x2600, 0x2CFF, OS_MEM_REGION_WORKSPACE },
    { "transient", 0x2D00, 0x7EFF, OS_MEM_REGION_TRANSIENT },
    { "guard", 0x7F00, 0x7FFF, OS_MEM_REGION_RESERVED },
    { "os vectors", 0x8000, 0x80FF, OS_MEM_REGION_OS },
    { "system", 0x8100, 0xFDFF, OS_MEM_REGION_SYSTEM },
    { "i/o", 0xFE00, 0xFEFF, OS_MEM_REGION_IO },
    { "high ram", 0xFF00, 0xFFFF, OS_MEM_REGION_RESERVED }
};
#elif defined(_Z80)
static const os_memory_region_t os_memory_regions[] = {
    { "reserved", 0x2000, 0x25FF, OS_MEM_REGION_RESERVED },
    { "workspace", 0x2600, 0x2BFF, OS_MEM_REGION_WORKSPACE },
    { "guard", 0x2C00, 0x2CFF, OS_MEM_REGION_RESERVED },
    { "transient low", 0x2D00, 0x3FFF, OS_MEM_REGION_TRANSIENT },
    { "bank window", 0x4000, 0x7FFF, OS_MEM_REGION_BANKED },
    { "stack", 0x8000, 0x83FF, OS_MEM_REGION_RESERVED },
    { "system", 0x8400, 0xF7FF, OS_MEM_REGION_SYSTEM },
    { "high state", 0xF800, 0xFCFF, OS_MEM_REGION_RESERVED },
    { "os vectors", 0xFD00, 0xFDFF, OS_MEM_REGION_OS },
    { "cmd/cache", 0xFE00, 0xFE8F, OS_MEM_REGION_OS },
    { "reserved", 0xFF00, 0xFFFF, OS_MEM_REGION_RESERVED }
};
#else
static const os_memory_region_t os_memory_regions[] = {
    { "transient", TRANSIENT_LOAD_ADDR, TRANSIENT_LOAD_ADDR + TRANSIENT_MAX_SIZE - 1, OS_MEM_REGION_TRANSIENT }
};
#endif

#define OS_MEMORY_REGION_COUNT ((unsigned char)(sizeof(os_memory_regions) / sizeof(os_memory_regions[0])))

static const char* os_strip_current_drive(const char* path) {
    if (path[0] != '\0' && path[1] == ':' && sys_ascii_upper_char(path[0]) == 'A') {
        return path + 2;
    }

    return path;
}

static unsigned char os_uses_supported_drive(const char* path) {
    return (unsigned char)(path[1] != ':' || sys_ascii_upper_char(path[0]) == 'A');
}

static unsigned char os_path_has_separator(const char* path) {
    while (*path != '\0') {
        if (*path == '/' || *path == '\\') {
            return 1;
        }
        path++;
    }

    return 0;
}

static unsigned char os_path_is_current_drive(const char* path) {
    return os_uses_supported_drive(path);
}

static unsigned char os_path_append_segment(char* out,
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
        out[(*len)++] = sys_ascii_upper_char(*start++);
    }
    out[*len] = '\0';
    return 1;
}

static unsigned char os_path_normalize_append(char* out,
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
        if (!os_path_append_segment(out, max_len, len, segment_start, path)) {
            return 0;
        }
    }
    return 1;
}

static unsigned char os_path_normalize(char* out,
                                       unsigned int max_len,
                                       const char* base,
                                       const char* path) {
    unsigned int len = 0;

    if (max_len == 0) {
        return 0;
    }
    out[0] = '\0';
    if (base != 0 && base[0] != '\0' && !os_path_normalize_append(out, max_len, &len, base)) {
        return 0;
    }
    if (path != 0 && path[0] != '\0' && !os_path_normalize_append(out, max_len, &len, path)) {
        return 0;
    }
    out[len] = '\0';
    return 1;
}

static unsigned char os_resolve_path(const char* path, char* resolved, unsigned int max_len, unsigned char use_current_dir) {
    const char* base = "";

    if (path == 0 || !os_uses_supported_drive(path)) {
        return 0;
    }

    path = os_strip_current_drive(path);
    if (path[0] == '/' || path[0] == '\\') {
        while (path[0] == '/' || path[0] == '\\') {
            path++;
        }
        use_current_dir = 0;
    }

    if (use_current_dir && os_current_dir[0] != '\0') {
        base = os_current_dir;
    }
    return os_path_normalize(resolved, max_len, base, path);
}

static unsigned char os_app_path_copy_segment(char* out,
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

static unsigned char os_app_path_normalize(const char* path, char* out, unsigned int out_max) {
    const char* segment_start;
    unsigned int len = 0;

    if (out_max == 0 || path == 0 || !os_path_is_current_drive(path)) {
        return 0;
    }

    path = os_strip_current_drive(path);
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
        if (!os_app_path_copy_segment(out, out_max, &len, segment_start, path)) {
            return 0;
        }
        out[len] = '\0';
    }

    return 1;
}

static unsigned char os_path_join(char* dst,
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

static unsigned char os_path_split_dir_pattern(const char* arg,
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
    sys_strcopy(pattern, "*", pattern_max);
    if (arg == 0 || arg[0] == '\0') {
        return 1;
    }
    if (!os_app_path_normalize(arg, normalized, sizeof(normalized))) {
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
        if (!sys_has_wildcard(path)) {
            if (sys_strlen(path) >= dirname_max) {
                return 0;
            }
            sys_strcopy(dirname, path, dirname_max);
            return 1;
        }
        if (sys_strlen(path) >= pattern_max) {
            return 0;
        }
        sys_strcopy(pattern, path, pattern_max);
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
    if (sys_strlen(last_sep + 1) >= pattern_max) {
        return 0;
    }
    sys_strcopy(pattern, last_sep + 1, pattern_max);

    return (unsigned char)(pattern[0] != '\0');
}

static void os_fat_invalidate_media_cache(void) {
    fat_invalidate_media_info_cache();
}

static unsigned char os_file_handle_is_valid(unsigned char handle) {
    return (unsigned char)(handle < OS_MAX_FILE_HANDLES && os_file_handles[handle].valid);
}

static void os_file_close(unsigned char handle) {
    if (handle < OS_MAX_FILE_HANDLES) {
        os_file_handles[handle].valid = 0;
        os_file_handles[handle].offset = 0;
    }
}

static void os_file_close_all(void) {
    unsigned char i;

    for (i = 0; i < OS_MAX_FILE_HANDLES; i++) {
        os_file_close(i);
    }
}

static fat_status_t os_file_open_read(const char* filename, unsigned char* handle) {
    fat_status_t status;
    unsigned char i;

    if (handle != 0) {
        *handle = OS_INVALID_HANDLE;
    }
    if (handle == 0) {
        return FAT_ERR_FORMAT;
    }

    if (!os_resolve_path(filename, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    for (i = 0; i < OS_MAX_FILE_HANDLES; i++) {
        if (!os_file_handles[i].valid) {
            break;
        }
    }
    if (i >= OS_MAX_FILE_HANDLES) {
        return FAT_ERR_DENIED;
    }

    status = fat_find_path(os_path_buffer, &os_file_handles[i].entry);
    if (status != FAT_OK) {
        return status;
    }
    if (os_file_handles[i].entry.is_dir) {
        os_file_handles[i].entry.is_valid = 0;
        return FAT_ERR_NOTFOUND;
    }

    os_file_handles[i].offset = 0;
    memset(os_file_handles[i].entry.filename,0,sizeof(fat_read_cursor_t));
    os_file_handles[i].valid = 1;
    *handle = i;
    return FAT_OK;
}

static fat_status_t os_file_read(unsigned char handle, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read) {
    fat_status_t status;
    os_file_handle_t* file;
    fat_read_cursor_t cursor;
    unsigned int max_read;

    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (!os_file_handle_is_valid(handle) || bytes_read == 0) {
        return FAT_ERR_FORMAT;
    }
    file = &os_file_handles[handle];
    if (file->offset == 0xFFFFU) {
        return FAT_OK;
    }
    max_read = (unsigned int)(0xFFFFU - file->offset);
    if (max_bytes > max_read) {
        max_bytes = max_read;
    }

    memcpy(&cursor,file->entry.filename,sizeof cursor);
    status = fat_read_file_bytes_cursor(&file->entry,file->offset,buffer,max_bytes,bytes_read,&cursor);
    memcpy(file->entry.filename,&cursor,sizeof cursor);
    if (status == FAT_OK) {
        file->offset += *bytes_read;
    }
    return status;
}

static fat_status_t os_file_read_bank(unsigned char bank,
                                      unsigned int offset,
                                      unsigned char handle,
                                      unsigned int max_bytes,
                                      unsigned int* bytes_read) {
    fat_status_t status;
    unsigned char bank_status;

    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (bytes_read == 0 || offset >= MEMORY_BANK_WINDOW_SIZE) {
        return FAT_ERR_FORMAT;
    }
    if (max_bytes > (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset)) {
        max_bytes = (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset);
    }

#if defined(_6502)
    {
        unsigned char buffer[128];
        unsigned int total = 0;

        while (total < max_bytes) {
            unsigned int request = (unsigned int)(max_bytes - total);
            unsigned int count;
            if (request > sizeof(buffer)) {
                request = sizeof(buffer);
            }
            status = os_file_read(handle, buffer, request, &count);
            if (status != FAT_OK || count == 0) {
                *bytes_read = total;
                return status;
            }
            bank_status = memory_bank_write_raw(bank,
                                                (unsigned int)(offset + total),
                                                buffer,
                                                count);
            if (bank_status != MEMORY_BANK_OK) {
                return bank_status == MEMORY_BANK_UNSUPPORTED ? FAT_ERR_MEDIA : FAT_ERR_DENIED;
            }
            total = (unsigned int)(total + count);
            if (count < request) {
                break;
            }
        }
        *bytes_read = total;
        return FAT_OK;
    }
#else
    bank_status = memory_bank_select_app(bank);
    if (bank_status != MEMORY_BANK_OK) {
        return bank_status == MEMORY_BANK_UNSUPPORTED ? FAT_ERR_MEDIA : FAT_ERR_DENIED;
    }
    status = os_file_read(handle,
                          (unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset),
                          max_bytes,
                          bytes_read);
    memory_bank_flat();
    return status;
#endif
}

static void os_fill_file_info(os_file_info_t* info, const fat_dirent_t* entry) {
    sys_strcopy(info->filename, entry->filename, sizeof(info->filename));
    info->file_size = entry->file_size;
    info->write_time = entry->write_time;
    info->write_date = entry->write_date;
    info->attributes = entry->attributes;
    info->is_dir = entry->is_dir;
}

static fat_status_t os_dir_open(const char* dirname) {
    fat_status_t status;

    os_dir_open_valid = 0;
    if (!os_resolve_path(dirname == 0 ? "" : dirname, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_dir_open(os_path_buffer);
    if (status != FAT_OK) {
        return status;
    }
    os_dir_open_valid = 1;
    return FAT_OK;
}

static fat_status_t os_dir_read(os_file_info_t* info, unsigned char* found) {
    fat_dirent_t entry;
    fat_status_t status;

    if (!os_dir_open_valid || info == 0 || found == 0) {
        return FAT_ERR_FORMAT;
    }

    status = fat_dir_read_next(&entry, found);
    if (status != FAT_OK) {
        return status;
    }
    if (!*found) {
        os_dir_open_valid = 0;
        return FAT_OK;
    }

    os_fill_file_info(info, &entry);
    return FAT_OK;
}

static void os_dir_close(void) {
    os_dir_open_valid = 0;
}

void os_transient_cleanup(void) {
    memory_bank_flat();
    os_file_close_all();
    os_dir_close();
}

fat_status_t os_find_path(const char* path, fat_dirent_t* entry) {
    if (entry == 0 || !os_resolve_path(path, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_find_path(os_path_buffer, entry);
}

fat_status_t os_chdir(const char* path) {
    fat_dirent_t entry;
    fat_status_t status;

    if (path != 0 && path[0] == '.' && path[1] == '\0') {
        return FAT_OK;
    }
    if (!os_resolve_path(path == 0 ? "" : path, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    if (os_path_buffer[0] == '\0') {
        os_current_dir[0] = '\0';
        return FAT_OK;
    }

    status = fat_find_path(os_path_buffer, &entry);
    if (status != FAT_OK) {
        return status;
    }
    if (!entry.is_dir) {
        return FAT_ERR_NOTFOUND;
    }

    sys_strcopy(os_current_dir, os_path_buffer, sizeof(os_current_dir));
    return FAT_OK;
}

void os_getcwd(char* buffer, unsigned int max_len) {
    if (buffer == 0 || max_len == 0) {
        return;
    }

    {
        unsigned int i = 0;
        while (os_current_dir[i] != '\0') {
            if (i >= max_len - 1) {
                buffer[0] = '\0';
                return;
            }
            buffer[i] = (os_current_dir[i] == '/') ? '\\' : os_current_dir[i];
            i++;
        }
        buffer[i] = '\0';
    }
}

static int os_get_args(char* buffer, char* argv[], int max_args) {
    sys_strcopy(buffer, transient_command_line, TRANSIENT_CMDLINE_MAX);
    return sys_tokenize(buffer, argv, max_args);
}

void os_mem_get_info(os_memory_info_t* info) {
    if (info == 0) {
        return;
    }

#if defined(_6502)
    info->cpu = "6502";
#elif defined(_Z80)
    info->cpu = "Z80";
#else
    info->cpu = "unknown";
#endif
    info->visible_ram_kb = 64;
    info->rom_reclaimed = 1;
    {
        memory_bank_info_t bank_info;

        memory_bank_get_info(&bank_info);
        info->banked_supported = bank_info.supported;
    }
    info->region_count = OS_MEMORY_REGION_COUNT;
}

unsigned char os_mem_get_region(unsigned char index, os_memory_region_t* region) {
    if (region == 0 || index >= OS_MEMORY_REGION_COUNT) {
        return 0;
    }

    *region = os_memory_regions[index];
    return 1;
}

static void os_install_call_gate(void) {
    unsigned char* gate = (unsigned char*)OS_CALL_ADDR;
    unsigned int target = (unsigned int)os_machine_call_entry;

#if defined(_Z80)
    gate[0] = 0xC3;
#elif defined(_6502)
    gate[0] = 0x4C;
#else
    gate[0] = 0x00;
#endif
    gate[1] = (unsigned char)target;
    gate[2] = (unsigned char)(target >> 8);
}

void os_init(void) {
    transient_cache_t* cache = transient_cache;

    os->abi_version = OS_ABI_VERSION;
    os->command_line = transient_command_line;
    os->console_putc = console_putc;
    os->console_puts = console_puts;
    os->console_getline = console_getline;
    os->console_put_hex8 = console_put_hex8;
    os->console_put_hex16 = console_put_hex16;
    os->console_put_dec16 = console_put_dec16;
    os->file_open_read = os_file_open_read;
    os->file_read = os_file_read;
    os->file_close = os_file_close;
    os->dir_open = os_dir_open;
    os->dir_read = os_dir_read;
    os->dir_close = os_dir_close;
    os->strcmp = sys_strcmp;
    os->strchr = sys_strchr;
    os->strlen = sys_strlen;
    os->strcopy = sys_strcopy;
    os->parse_hex_byte = sys_parse_hex_byte;
    os->parse_hex_word = sys_parse_hex_word;
    os->parse_address_arg = sys_parse_address_arg;
    os->parse_hex_byte_arg = sys_parse_hex_byte_arg;
    os->parse_dec_u8_arg = sys_parse_dec_u8_arg;
    os->parse_number_arg = sys_parse_number_arg;
    os->parse_number_u8_arg = sys_parse_number_u8_arg;
    os->get_args = os_get_args;
    os->vera_clear = vera_clear;
    os->vera_putc = vera_putc;
    os->vera_goto = vera_goto;
    os->getcwd = os_getcwd;
    os->has_wildcard = sys_has_wildcard;
    os->wildcard_match = sys_wildcard_match;
    os->path_resolve = os_resolve_path;
    os->path_has_separator = os_path_has_separator;
    os->path_is_current_drive = os_path_is_current_drive;
    os->path_strip_current_drive = os_strip_current_drive;
    os->path_normalize = os_app_path_normalize;
    os->path_split_dir_pattern = os_path_split_dir_pattern;
    os->path_join = os_path_join;
    os->mem_get_info = os_mem_get_info;
    os->mem_get_region = os_mem_get_region;
    os->mem_bank_get_info = memory_bank_get_info;
    os->fat_invalidate_media_cache = os_fat_invalidate_media_cache;
    os->mem_bank_alloc = memory_bank_alloc;
    os->mem_bank_free = memory_bank_free;
    os->mem_bank_is_allocated = memory_bank_is_allocated;
    os->mem_bank_object_register = memory_bank_object_register;
    os->mem_bank_object_get = memory_bank_object_get;
    os->mem_bank_object_release = memory_bank_object_release;
    os->mem_bank_object_read = memory_bank_object_read;
    os->mem_bank_file_read = os_file_read_bank;
    os->input_poll = sys_input_poll_event;
    os->mem_bank_object_write = memory_bank_object_write;
    os_install_call_gate();
    cache->valid = 0;
    os_current_dir[0] = '\0';
    memory_bank_pool_reset();
    os_transient_cleanup();
}
