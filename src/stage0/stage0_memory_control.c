#include "memory_control.h"

#ifndef MEMORY_FULL_RAM_CONTROL_ADDR
#define MEMORY_FULL_RAM_CONTROL_ADDR 0x8003
#endif

#define MEMORY_FULL_RAM_CONTROL_VALUE 0x04

#if defined(_Z80)
#define MEMORY_BANK_CONTROL_PORT 0x00
#define MEMORY_BANK_CONTROL_ROM_DISABLED 0x01

void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#ifndef MEMORY_RECLAIM_PROBE_ADDR
#define MEMORY_RECLAIM_PROBE_ADDR 0x2000
#endif

static void stage0_memory_write_control(unsigned char value) {
    unsigned int port_and_value = ((unsigned int)MEMORY_BANK_CONTROL_PORT << 8) | value;

    z80_io_write_asm(port_and_value);
}

static unsigned char stage0_memory_probe_low_ram(void) {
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
#endif

#if defined(_6502)
#ifndef MEMORY_HIGH_BSS_ADDR
#define MEMORY_HIGH_BSS_ADDR 0xF000
#endif
#ifndef MEMORY_HIGH_BSS_SIZE
#define MEMORY_HIGH_BSS_SIZE 0x0E00
#endif

static void stage0_memory_clear_high_bss(void) {
    unsigned char* p = (unsigned char*)MEMORY_HIGH_BSS_ADDR;
    unsigned int size = MEMORY_HIGH_BSS_SIZE;

    while (size != 0) {
        *p++ = 0;
        size--;
    }
}
#endif

unsigned char memory_can_reclaim_boot_rom(void) {
    return 1;
}

unsigned char memory_reclaim_boot_rom(void) {
#if defined(_Z80)
    stage0_memory_write_control(MEMORY_BANK_CONTROL_ROM_DISABLED);
    if (!stage0_memory_probe_low_ram()) {
        return MEMORY_RECLAIM_BOOT_ROM_UNSUPPORTED;
    }
    return MEMORY_RECLAIM_BOOT_ROM_DONE;
#elif defined(_6502)
    *((volatile unsigned char*)MEMORY_FULL_RAM_CONTROL_ADDR) = MEMORY_FULL_RAM_CONTROL_VALUE;
    stage0_memory_clear_high_bss();
    return MEMORY_RECLAIM_BOOT_ROM_DONE;
#else
    return MEMORY_RECLAIM_BOOT_ROM_UNSUPPORTED;
#endif
}
