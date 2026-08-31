#ifndef MEMORY_CONTROL_H
#define MEMORY_CONTROL_H

#include "fat_read.h"

#define MEMORY_RECLAIM_BOOT_ROM_UNSUPPORTED 0
#define MEMORY_RECLAIM_BOOT_ROM_DONE 1

#define MEMORY_BANK_UNSUPPORTED 0
#define MEMORY_BANK_OK 1
#define MEMORY_BANK_BAD_RANGE 2
#define MEMORY_BANK_RESERVED 3
#define MEMORY_BANK_NO_FREE 4
#define MEMORY_BANK_NOT_FOUND 5
#define MEMORY_BANK_IN_USE 6

#define MEMORY_BANK_WINDOW_BASE 0x4000
#define MEMORY_BANK_WINDOW_SIZE 0x4000
#define MEMORY_BANK_TOTAL_BANKS 32
#define MEMORY_BANK_FIRST_SAFE_BANK 4
#define MEMORY_BANK_OS_FIRST_BANK 4
#define MEMORY_BANK_OS_BANK_COUNT 4
#define MEMORY_BANK_APP_FIRST_BANK 8
#define MEMORY_BANK_APP_BANK_COUNT 24
#define MEMORY_BANK_OBJECT_MAX 4
#define MEMORY_BANK_OBJECT_NAME_LEN 13
#define MEMORY_BANK_OBJECT_MAX_BANKS 4

typedef struct {
    unsigned char supported;
    unsigned int window_base;
    unsigned int window_size;
    unsigned char total_banks;
    unsigned char first_safe_bank;
    unsigned char os_first_bank;
    unsigned char os_bank_count;
    unsigned char app_first_bank;
    unsigned char app_bank_count;
} memory_bank_info_t;

typedef struct {
    unsigned char id;
    unsigned char used;
    char name[MEMORY_BANK_OBJECT_NAME_LEN];
    unsigned int size;
    unsigned char bank_count;
    unsigned char banks[MEMORY_BANK_OBJECT_MAX_BANKS];
} memory_bank_object_info_t;

unsigned char memory_can_reclaim_boot_rom(void);
unsigned char memory_reclaim_boot_rom(void);
void memory_bank_get_info(memory_bank_info_t* info);
unsigned char memory_bank_select(unsigned char bank);
void memory_bank_flat(void);
unsigned char memory_bank_read_byte(unsigned char bank, unsigned int offset, unsigned char* value);
unsigned char memory_bank_write_byte(unsigned char bank, unsigned int offset, unsigned char value);
unsigned char memory_bank_read(unsigned char bank,
                               unsigned int offset,
                               unsigned char* buffer,
                               unsigned int length,
                               unsigned int* bytes_read);
fat_status_t memory_bank_file_read(unsigned char bank,
                                   unsigned int offset,
                                   unsigned char handle,
                                   unsigned int max_bytes,
                                   unsigned int* bytes_read);
void memory_bank_pool_reset(void);
unsigned char memory_bank_alloc(unsigned char* bank);
unsigned char memory_bank_free(unsigned char bank);
unsigned char memory_bank_is_allocated(unsigned char bank, unsigned char* allocated);
unsigned char memory_bank_object_register(const char* name,
                                          unsigned int size,
                                          const unsigned char* banks,
                                          unsigned char bank_count,
                                          unsigned char* object_id);
unsigned char memory_bank_object_get(unsigned char index, memory_bank_object_info_t* info);
unsigned char memory_bank_object_release(unsigned char object_id);
unsigned char memory_bank_object_read(unsigned char object_id,
                                      unsigned int offset,
                                      unsigned char* buffer,
                                      unsigned int length,
                                      unsigned int* bytes_read);

#endif
