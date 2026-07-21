#ifndef MEMORY_CONTROL_H
#define MEMORY_CONTROL_H

#define MEMORY_RECLAIM_BOOT_ROM_UNSUPPORTED 0
#define MEMORY_RECLAIM_BOOT_ROM_DONE 1

unsigned char memory_can_reclaim_boot_rom(void);
unsigned char memory_reclaim_boot_rom(void);

#endif
