#ifndef BOOT_HANDOFF_H
#define BOOT_HANDOFF_H

#define BOOT_HANDOFF_MAGIC 0x4A52
#define BOOT_HANDOFF_PARAM_ADDR 0x7000
#define BOOT_HANDOFF_SECTOR_LIST_ADDR 0x7010
#define BOOT_HANDOFF_MAX_SECTORS 96

typedef struct {
    unsigned int magic;
    unsigned int image_size;
    unsigned int sector_count;
    unsigned int sector_list_addr;
    unsigned int load_addr;
    unsigned int entry_addr;
    unsigned char high_capacity;
} boot_handoff_t;

#define BOOT_HANDOFF_PARAMS ((boot_handoff_t*)BOOT_HANDOFF_PARAM_ADDR)

#endif
