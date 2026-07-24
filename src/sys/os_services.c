#include "os.h"
#include "commands.h"
#include "console.h"
#include "fat_read.h"
#include "platform.h"
#include "sys_util.h"

unsigned char os_transient_return_code;

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(push, "HIGHBSS")
#endif

static fat_dirent_t os_open_file;
static unsigned int os_open_file_offset;
static unsigned char os_open_file_valid;
static unsigned char os_dir_open_valid;
static char os_current_dir[FAT_MAX_FILENAME];
static char os_path_buffer[OS_PATH_MAX];

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif

#if defined(_6502)
static const os_memory_region_t os_memory_regions[] = {
    { "zp/runtime", 0x0000, 0x0019, OS_MEM_REGION_RESERVED },
    { "cpu stack", 0x0100, 0x01FF, OS_MEM_REGION_RESERVED },
    { "reserved", 0x2000, 0x27FF, OS_MEM_REGION_RESERVED },
    { "workspace", 0x2800, 0x37FF, OS_MEM_REGION_WORKSPACE },
    { "transient", 0x4000, 0x7EFF, OS_MEM_REGION_TRANSIENT },
    { "guard", 0x7F00, 0x7FFF, OS_MEM_REGION_RESERVED },
    { "os vectors", 0x8000, 0x80FF, OS_MEM_REGION_OS },
    { "system", 0x8100, 0xFDFF, OS_MEM_REGION_SYSTEM },
    { "i/o", 0xFE00, 0xFEFF, OS_MEM_REGION_IO },
    { "high ram", 0xFF00, 0xFFFF, OS_MEM_REGION_RESERVED }
};
#elif defined(_Z80)
static const os_memory_region_t os_memory_regions[] = {
    { "reserved", 0x2000, 0x27FF, OS_MEM_REGION_RESERVED },
    { "workspace", 0x2800, 0x3FFF, OS_MEM_REGION_WORKSPACE },
    { "transient", 0x4000, 0x7FFF, OS_MEM_REGION_TRANSIENT },
    { "system", 0x8400, 0xE6FF, OS_MEM_REGION_SYSTEM },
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

static unsigned char os_copy_path(char* dst, unsigned int max_len, const char* src) {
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

static unsigned char os_join_path(char* dst, unsigned int max_len, const char* dir, const char* file) {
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

static unsigned char os_resolve_path(const char* path, char* resolved, unsigned int max_len, unsigned char use_current_dir) {
    if (path == 0 || !os_uses_supported_drive(path)) {
        return 0;
    }

    path = os_strip_current_drive(path);
    if (path[0] == '/' || path[0] == '\\') {
        path++;
        use_current_dir = 0;
    }

    if (path[0] == '\0' || (path[0] == '.' && path[1] == '\0')) {
        if (use_current_dir) {
            return os_copy_path(resolved, max_len, os_current_dir);
        }
        return os_copy_path(resolved, max_len, "");
    }
    if (path[0] == '.' && path[1] == '.' && path[2] == '\0') {
        return os_copy_path(resolved, max_len, "");
    }

    if (use_current_dir && os_current_dir[0] != '\0' && !os_path_has_separator(path)) {
        return os_join_path(resolved, max_len, os_current_dir, path);
    }

    return os_copy_path(resolved, max_len, path);
}

static void os_exec_command(const char* command_line) {
    commands_execute(command_line);
}

static char os_console_getc(void) {
    return platform_console_getc();
}

static fat_status_t os_fat_get_volume_label(char* label, unsigned int max_len) {
    return fat_get_volume_label(label, max_len);
}

static fat_status_t os_fat_get_media_info(fat_media_info_t* info) {
    return fat_get_media_info(info);
}

static fat_status_t os_file_open_read(const char* filename) {
    fat_status_t status;

    os_open_file_valid = 0;
    os_open_file_offset = 0;
    if (!os_resolve_path(filename, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    status = fat_find_path(os_path_buffer, &os_open_file);
    if (status != FAT_OK) {
        return status;
    }
    if (os_open_file.is_dir) {
        os_open_file.is_valid = 0;
        return FAT_ERR_NOTFOUND;
    }

    os_open_file_valid = 1;
    return FAT_OK;
}

static fat_status_t os_file_read(unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read) {
    fat_status_t status;
    unsigned int max_read;

    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (!os_open_file_valid || bytes_read == 0) {
        return FAT_ERR_FORMAT;
    }
    if (os_open_file_offset == 0xFFFFU) {
        return FAT_OK;
    }
    max_read = (unsigned int)(0xFFFFU - os_open_file_offset);
    if (max_bytes > max_read) {
        max_bytes = max_read;
    }

    status = fat_read_file_bytes(&os_open_file, os_open_file_offset, buffer, max_bytes, bytes_read);
    if (status == FAT_OK) {
        os_open_file_offset += *bytes_read;
    }
    return status;
}

static void os_file_close(void) {
    os_open_file_valid = 0;
    os_open_file_offset = 0;
}

static void os_fill_file_info(os_file_info_t* info, const fat_dirent_t* entry) {
    sys_strcopy(info->filename, entry->filename, sizeof(info->filename));
    info->file_size = entry->file_size;
    info->attributes = entry->attributes;
    info->is_dir = entry->is_dir;
}

static fat_status_t os_file_stat(const char* filename, os_file_info_t* info) {
    fat_dirent_t entry;
    fat_status_t status;

    if (info == 0 || !os_resolve_path(filename, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_path(os_path_buffer, &entry);
    if (status != FAT_OK) {
        return status;
    }

    os_fill_file_info(info, &entry);
    return FAT_OK;
}

fat_status_t os_create_file_zero(const char* path) {
    if (!os_resolve_path(path, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_create_file_zero_path(os_path_buffer);
}

fat_status_t os_delete_file_zero(const char* path) {
    if (!os_resolve_path(path, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_delete_file_zero_path(os_path_buffer);
}

fat_status_t os_rename_file(const char* old_path, const char* new_filename) {
    if (new_filename == 0 || os_path_has_separator(os_strip_current_drive(new_filename))) {
        return FAT_ERR_NOTFOUND;
    }
    if (!os_resolve_path(old_path, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_rename_path(os_path_buffer, os_strip_current_drive(new_filename));
}

fat_status_t os_write_file_new(const char* path, const unsigned char* data, unsigned int length) {
    if (!os_resolve_path(path, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_write_file_new_path(os_path_buffer, data, length);
}

fat_status_t os_mkdir(const char* path) {
    if (!os_resolve_path(path, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_mkdir_path(os_path_buffer);
}

fat_status_t os_rmdir(const char* path) {
    if (!os_resolve_path(path, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }

    return fat_rmdir_path(os_path_buffer);
}

static fat_status_t os_dir_open(const char* dirname) {
    fat_status_t status;

    os_dir_open_valid = 0;
    if (!os_resolve_path(dirname == 0 ? "" : dirname, os_path_buffer, sizeof(os_path_buffer), 1)) {
        return FAT_ERR_NOTFOUND;
    }
    if (os_path_has_separator(os_path_buffer)) {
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
    if (!os_resolve_path(path == 0 ? "" : path, os_path_buffer, sizeof(os_path_buffer), 0)) {
        return FAT_ERR_NOTFOUND;
    }
    if (os_path_buffer[0] == '\0') {
        os_current_dir[0] = '\0';
        return FAT_OK;
    }
    if (os_path_has_separator(os_path_buffer)) {
        return FAT_ERR_NOTFOUND;
    }

    status = fat_find_path(os_path_buffer, &entry);
    if (status != FAT_OK) {
        return status;
    }
    if (!entry.is_dir) {
        return FAT_ERR_NOTFOUND;
    }

    sys_strcopy(os_current_dir, entry.filename, sizeof(os_current_dir));
    return FAT_OK;
}

void os_getcwd(char* buffer, unsigned int max_len) {
    if (buffer == 0 || max_len == 0) {
        return;
    }

    sys_strcopy(buffer, os_current_dir, max_len);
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
    info->banked_supported = 0;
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
    os->exec = os_exec_command;
    os->console_getc = os_console_getc;
    os->console_putc = console_putc;
    os->console_puts = console_puts;
    os->console_getline = console_getline;
    os->console_put_hex8 = console_put_hex8;
    os->console_put_hex16 = console_put_hex16;
    os->console_put_dec16 = console_put_dec16;
    os->console_put_dec32 = console_put_dec32;
    os->fat_find_file = fat_find_file;
    os->fat_find_file_in_dir = fat_find_file_in_dir;
    os->fat_read_file_bytes = fat_read_file_bytes;
    os->fat_get_volume_label = os_fat_get_volume_label;
    os->file_open_read = os_file_open_read;
    os->file_read = os_file_read;
    os->file_close = os_file_close;
    os->file_stat = os_file_stat;
    os->dir_open = os_dir_open;
    os->dir_read = os_dir_read;
    os->dir_close = os_dir_close;
    os->strcmp = sys_strcmp;
    os->strchr = sys_strchr;
    os->strlen = sys_strlen;
    os->strncpy = sys_strncpy;
    os->strcopy = sys_strcopy;
    os->tokenize = sys_tokenize;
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
    os->chdir = os_chdir;
    os->getcwd = os_getcwd;
    os->has_wildcard = sys_has_wildcard;
    os->wildcard_match = sys_wildcard_match;
    os->file_create_zero = os_create_file_zero;
    os->file_delete_zero = os_delete_file_zero;
    os->file_rename = os_rename_file;
    os->file_write_new = os_write_file_new;
    os->dir_create = os_mkdir;
    os->dir_remove = os_rmdir;
    os->mem_get_info = os_mem_get_info;
    os->mem_get_region = os_mem_get_region;
    os->fat_get_media_info = os_fat_get_media_info;
    os_install_call_gate();
    cache->valid = 0;
    os_current_dir[0] = '\0';
    os_file_close();
    os_dir_close();
}
