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

/* Boot-stage implementation in stage0_memory_control.c; not resident OS vectors. */
unsigned char memory_can_reclaim_boot_rom(void);
unsigned char memory_reclaim_boot_rom(void);
void memory_bank_get_info(memory_bank_info_t* info);
void memory_bank_flat(void);
unsigned char memory_bank_select_app(unsigned char bank);
#if defined(_Z80)
void memory_bank_os_workspace_map(void);
#endif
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
/* Shrink only. Preserve id/data prefix; release unused trailing banks. */
unsigned char memory_bank_object_truncate(unsigned char object_id,unsigned int size);
unsigned char memory_bank_object_read(unsigned char object_id,
                                      unsigned int offset,
                                      unsigned char* buffer,
                                      unsigned int length,
                                      unsigned int* bytes_read);
/* Strict bounded write to banks already owned by a catalog object. Transfer
 * buffers must be outside the mapped window; no bank selection is exposed. */
unsigned char memory_bank_object_write(unsigned char object_id,unsigned int offset,
    const unsigned char* buffer,unsigned int length,unsigned int* bytes_written);
unsigned char memory_bank_write_raw(unsigned char bank,
                                    unsigned int offset,
                                    const unsigned char* buffer,
                                    unsigned int length);

#endif
