#ifndef OS_H
#define OS_H

#include "fat_read.h"
#include "transient.h"

#define OS_ABI_VERSION 0x0011

#define OS_PATH_MAX 32

#define OS_FN_GET_VERSION  0x00
#define OS_FN_CONSOLE_PUTC 0x01
#define OS_FN_CONSOLE_PUTS 0x02
#define OS_FN_GET_CMDLINE  0x10
#define OS_FN_EXIT         0x40

#if defined(_Z80)
#define OS_VECTOR_ADDR 0xFD00
#define OS_CALL_ADDR   0xFD80
#elif defined(_6502)
#define OS_VECTOR_ADDR 0x8000
#define OS_CALL_ADDR   0x8078
#else
#define OS_VECTOR_ADDR 0x9F00
#define OS_CALL_ADDR   0x9F40
#endif

typedef struct {
    char filename[FAT_MAX_FILENAME];
    unsigned long file_size;
    unsigned char attributes;
    unsigned char is_dir;
} os_file_info_t;

#define OS_MEM_REGION_SYSTEM     1
#define OS_MEM_REGION_WORKSPACE  2
#define OS_MEM_REGION_TRANSIENT  3
#define OS_MEM_REGION_OS         4
#define OS_MEM_REGION_IO         5
#define OS_MEM_REGION_RESERVED   6
#define OS_MEM_REGION_BANKED     7

typedef struct {
    const char* cpu;
    unsigned int visible_ram_kb;
    unsigned char rom_reclaimed;
    unsigned char banked_supported;
    unsigned char region_count;
} os_memory_info_t;

typedef struct {
    const char* name;
    unsigned int start;
    unsigned int end;
    unsigned char type;
} os_memory_region_t;

typedef struct {
    unsigned int abi_version;
    const char* command_line;
    void (*exec)(const char* command_line);

    char (*console_getc)(void);
    void (*console_putc)(char c);
    void (*console_puts)(const char* s);
    void (*console_getline)(char* buffer, int maxlen);
    void (*console_put_hex8)(unsigned char value);
    void (*console_put_hex16)(unsigned int value);
    void (*console_put_dec16)(unsigned int value);
    void (*console_put_dec32)(unsigned long value);

    fat_status_t (*fat_find_file)(const char* filename, fat_dirent_t* entry);
    fat_status_t (*fat_find_file_in_dir)(const char* dirname, const char* filename, fat_dirent_t* entry);
    fat_status_t (*fat_read_file_bytes)(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read);
    fat_status_t (*fat_get_volume_label)(char* label, unsigned int max_len);
    fat_status_t (*file_open_read)(const char* filename);
    fat_status_t (*file_read)(unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read);
    void (*file_close)(void);
    fat_status_t (*file_stat)(const char* filename, os_file_info_t* info);
    fat_status_t (*dir_open)(const char* dirname);
    fat_status_t (*dir_read)(os_file_info_t* info, unsigned char* found);
    void (*dir_close)(void);

    int (*strcmp)(const char* a, const char* b);
    char* (*strchr)(char* s, char c);
    unsigned int (*strlen)(const char* s);
    char* (*strncpy)(char* dst, const char* src, unsigned int max_len);
    void (*strcopy)(char* dst, const char* src, unsigned int max_len);
    int (*tokenize)(char* cmd, char* argv[], int max_args);
    int (*parse_hex_byte)(const char* s, unsigned char* value);
    int (*parse_hex_word)(const char* s, unsigned int* value);
    int (*parse_address_arg)(const char* s, unsigned int* value);
    int (*parse_hex_byte_arg)(const char* s, unsigned char* value);
    int (*parse_dec_u8_arg)(const char* s, unsigned char* value);
    int (*parse_number_arg)(const char* s, unsigned int* value);
    int (*parse_number_u8_arg)(const char* s, unsigned char* value);
    int (*get_args)(char* buffer, char* argv[], int max_args);

    void (*vera_clear)(void);
    void (*vera_putc)(char c);
    void (*vera_goto)(unsigned char x, unsigned char y);
    fat_status_t (*chdir)(const char* path);
    void (*getcwd)(char* buffer, unsigned int max_len);
    unsigned char (*has_wildcard)(const char* s);
    unsigned char (*wildcard_match)(const char* pattern, const char* text);
    fat_status_t (*file_create_zero)(const char* filename);
    fat_status_t (*file_delete_zero)(const char* filename);
    fat_status_t (*file_rename)(const char* old_path, const char* new_filename);
    fat_status_t (*file_write_new)(const char* filename, const unsigned char* data, unsigned int length);
    fat_status_t (*dir_create)(const char* dirname);
    fat_status_t (*dir_remove)(const char* dirname);
    void (*mem_get_info)(os_memory_info_t* info);
    unsigned char (*mem_get_region)(unsigned char index, os_memory_region_t* region);
    fat_status_t (*fat_get_media_info)(fat_media_info_t* info);
} os_vector_table_t;

#define os ((os_vector_table_t*)OS_VECTOR_ADDR)

void os_init(void);
void os_machine_call_entry(void);
fat_status_t os_find_path(const char* path, fat_dirent_t* entry);
fat_status_t os_create_file_zero(const char* path);
fat_status_t os_delete_file_zero(const char* path);
fat_status_t os_rename_file(const char* old_path, const char* new_filename);
fat_status_t os_write_file_new(const char* path, const unsigned char* data, unsigned int length);
fat_status_t os_mkdir(const char* path);
fat_status_t os_rmdir(const char* path);
fat_status_t os_chdir(const char* path);
void os_getcwd(char* buffer, unsigned int max_len);
void os_mem_get_info(os_memory_info_t* info);
unsigned char os_mem_get_region(unsigned char index, os_memory_region_t* region);

#endif
