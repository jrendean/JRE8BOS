#ifndef OS_H
#define OS_H

#include "fat_read.h"
#include "driver_input_adapter.h"
#include "memory_control.h"
#include "transient.h"

#define OS_ABI_VERSION 0x002F

#define OS_PATH_MAX 32
#define OS_INVALID_HANDLE 0xFF
#define OS_MAX_FILE_HANDLES 4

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
    unsigned int write_time;
    unsigned int write_date;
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

typedef input_adapter_message_t os_input_event_t;

typedef struct {
    unsigned int abi_version;
    const char* command_line;

    void (*console_putc)(char c);
    void (*console_puts)(const char* s);
    void (*console_getline)(char* buffer, int maxlen);
    void (*console_put_hex8)(unsigned char value);
    void (*console_put_hex16)(unsigned int value);
    void (*console_put_dec16)(unsigned int value);

    fat_status_t (*file_open_read)(const char* filename, unsigned char* handle);
    fat_status_t (*file_read)(unsigned char handle, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read);
    void (*file_close)(unsigned char handle);
    fat_status_t (*dir_open)(const char* dirname);
    fat_status_t (*dir_read)(os_file_info_t* info, unsigned char* found);
    void (*dir_close)(void);

    int (*strcmp)(const char* a, const char* b);
    char* (*strchr)(char* s, char c);
    unsigned int (*strlen)(const char* s);
    void (*strcopy)(char* dst, const char* src, unsigned int max_len);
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
    void (*getcwd)(char* buffer, unsigned int max_len);
    unsigned char (*has_wildcard)(const char* s);
    unsigned char (*wildcard_match)(const char* pattern, const char* text);
    unsigned char (*path_resolve)(const char* path, char* resolved, unsigned int max_len, unsigned char use_current_dir);
    unsigned char (*path_has_separator)(const char* path);
    unsigned char (*path_is_current_drive)(const char* path);
    const char* (*path_strip_current_drive)(const char* path);
    unsigned char (*path_normalize)(const char* path, char* out, unsigned int out_max);
    unsigned char (*path_split_dir_pattern)(const char* arg,
                                            char* dirname,
                                            unsigned int dirname_max,
                                            char* pattern,
                                            unsigned int pattern_max);
    unsigned char (*path_join)(char* dst,
                               unsigned int max_len,
                               const char* dir,
                               const char* file);
    void (*mem_get_info)(os_memory_info_t* info);
    unsigned char (*mem_get_region)(unsigned char index, os_memory_region_t* region);
    void (*mem_bank_get_info)(memory_bank_info_t* info);
    void (*fat_invalidate_media_cache)(void);
    unsigned char (*mem_bank_alloc)(unsigned char* bank);
    unsigned char (*mem_bank_free)(unsigned char bank);
    unsigned char (*mem_bank_is_allocated)(unsigned char bank, unsigned char* allocated);
    unsigned char (*mem_bank_object_register)(const char* name,
                                              unsigned int size,
                                              const unsigned char* banks,
                                              unsigned char bank_count,
                                              unsigned char* object_id);
    unsigned char (*mem_bank_object_get)(unsigned char index, memory_bank_object_info_t* info);
    unsigned char (*mem_bank_object_release)(unsigned char object_id);
    unsigned char (*mem_bank_object_read)(unsigned char object_id,
                                          unsigned int offset,
                                          unsigned char* buffer,
                                          unsigned int length,
                                          unsigned int* bytes_read);
    fat_status_t (*mem_bank_file_read)(unsigned char bank,
                                       unsigned int offset,
                                       unsigned char handle,
                                       unsigned int max_bytes,
                                       unsigned int* bytes_read);
    /* Idle returns immediately; serial ESC permits bounded CSI lookahead.
     * Timing/ownership: docs/sdk/SERIAL_INPUT.md. ABI layout is unchanged. */
    unsigned char (*input_poll)(os_input_event_t* event);
    unsigned char (*mem_bank_object_write)(unsigned char object_id,
                                           unsigned int offset,
                                           const unsigned char* buffer,
                                           unsigned int length,
                                           unsigned int* bytes_written);
    unsigned char (*mem_bank_object_truncate)(unsigned char object_id,unsigned int size);
} os_vector_table_t;

#if defined(_6502) || defined(_Z80)
typedef char os_vector_fits_call_gate[(sizeof(os_vector_table_t)<=OS_CALL_ADDR-OS_VECTOR_ADDR)?1:-1];
#endif

#define os ((os_vector_table_t*)OS_VECTOR_ADDR)

void os_init(void);
void os_machine_call_entry(void);
void os_transient_cleanup(void);
fat_status_t os_find_path(const char* path, fat_dirent_t* entry);
fat_status_t os_chdir(const char* path);
void os_getcwd(char* buffer, unsigned int max_len);
void os_mem_get_info(os_memory_info_t* info);
unsigned char os_mem_get_region(unsigned char index, os_memory_region_t* region);

#endif
