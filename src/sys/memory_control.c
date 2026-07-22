#include "memory_control.h"

/*
 * This is the system-side policy hook for reclaiming boot ROM address space.
 * Current supported systems always run from RAM and reclaim ROM during startup.
 */
#ifndef MEMORY_FULL_RAM_CONTROL_ADDR
#define MEMORY_FULL_RAM_CONTROL_ADDR 0x8003
#endif

#define MEMORY_FULL_RAM_CONTROL_VALUE 0x04

#if defined(_Z80) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#ifndef MEMORY_RECLAIM_PROBE_ADDR
#define MEMORY_RECLAIM_PROBE_ADDR 0x2000
#endif

static unsigned char memory_probe_low_ram(void) {
    volatile unsigned char* p = (volatile unsigned char*)MEMORY_RECLAIM_PROBE_ADDR;
    unsigned char old_value = *p;
    unsigned char ok;

    *p = 0xA5;
    ok = (unsigned char)(*p == 0xA5);
    *p = 0x5A;
    ok = (unsigned char)(ok && *p == 0x5A);
    *p = old_value;
    return ok;
}
#else
#define memory_probe_low_ram() 1
#endif

#if defined(_6502) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#ifndef MEMORY_HIGH_BSS_ADDR
#define MEMORY_HIGH_BSS_ADDR 0xF000
#endif
#ifndef MEMORY_HIGH_BSS_SIZE
#define MEMORY_HIGH_BSS_SIZE 0x0E00
#endif

static void memory_clear_high_bss(void) {
    unsigned char* p = (unsigned char*)MEMORY_HIGH_BSS_ADDR;
    unsigned int size = MEMORY_HIGH_BSS_SIZE;

    while (size != 0) {
        *p++ = 0;
        size--;
    }
}
#else
#define memory_clear_high_bss() ((void)0)
#endif

unsigned char memory_can_reclaim_boot_rom(void) {
    return 1;
}

unsigned char memory_reclaim_boot_rom(void) {
#if defined(_Z80)
    #asm
        xor     a
        out     (0),a
        out     (1),a
        out     (2),a
        out     (3),a
        out     (4),a
        out     (5),a
        out     (6),a
        out     (7),a
    #endasm
    if (!memory_probe_low_ram()) {
        return MEMORY_RECLAIM_BOOT_ROM_UNSUPPORTED;
    }
    return MEMORY_RECLAIM_BOOT_ROM_DONE;
#elif defined(_6502)
    *((volatile unsigned char*)MEMORY_FULL_RAM_CONTROL_ADDR) = MEMORY_FULL_RAM_CONTROL_VALUE;
    memory_clear_high_bss();
    return MEMORY_RECLAIM_BOOT_ROM_DONE;
#else
    return MEMORY_RECLAIM_BOOT_ROM_UNSUPPORTED;
#endif
}
