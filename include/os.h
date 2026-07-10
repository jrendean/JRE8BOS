#ifndef OS_H
#define OS_H

#include "block_device.h"
#include "fat_read.h"
#include "transient.h"

#define OS_ABI_VERSION 0x0001

#define OS_FN_GET_VERSION  0x00
#define OS_FN_CONSOLE_PUTC 0x01
#define OS_FN_CONSOLE_PUTS 0x02
#define OS_FN_GET_CMDLINE  0x10
#define OS_FN_EXIT         0x40

#if defined(_Z80)
#define OS_VECTOR_ADDR 0xBF00
#define OS_CALL_ADDR   0xBF40
#elif defined(_6502)
#define OS_VECTOR_ADDR 0x5F00
#define OS_CALL_ADDR   0x5F40
#else
#define OS_VECTOR_ADDR 0x9F00
#define OS_CALL_ADDR   0x9F40
#endif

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
    void (*dump_registers)(void);

    unsigned char (*block_set_backend)(block_device_backend_t backend);
    block_device_status_t (*block_init)(void);
    block_device_status_t (*block_read)(unsigned int lba, unsigned char* buffer);
    unsigned char (*block_is_ready)(void);
    block_device_backend_t (*block_get_backend)(void);

    fat_status_t (*fat_find_file)(const char* filename, fat_dirent_t* entry);
    fat_status_t (*fat_find_file_in_dir)(const char* dirname, const char* filename, fat_dirent_t* entry);
    fat_status_t (*fat_read_file_bytes)(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read);
    fat_status_t (*fat_list_files)(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count);
    fat_status_t (*fat_get_volume_label)(char* label, unsigned int max_len);
} os_vector_table_t;

#define os ((os_vector_table_t*)OS_VECTOR_ADDR)

void os_init(void);
void os_machine_call_entry(void);

#endif
