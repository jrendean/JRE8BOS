#include "app_platform_vera.h"

#if defined(_Z80)
#define APP_VERA_BASE APP_VERA_HOST_BASE

void app_platform_vera_write_reg(unsigned char reg, unsigned char value) {
    z80_io_write_asm(((unsigned int)(APP_VERA_BASE + reg) << 8) | value);
}

#if !defined(APP_VERA_TRANSFER_ONLY) || defined(APP_VERA_READ)
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    return z80_io_read_asm((unsigned char)(APP_VERA_BASE + reg));
}
#endif
#else
#define APP_VERA_BASE APP_VERA_HOST_BASE
#define APP_MMIO8(address) (*((volatile unsigned char*)(address)))

/* Keep the full address runtime-valued. cc65 otherwise emits STA $FE60,X;
 * indexed-store bus reads can advance DATA0 before its intended write on
 * affected 6502 variants. Match the resident driver's unindexed STA (ptr). */
static volatile unsigned int app_vera_mmio_base = APP_VERA_BASE;

void app_platform_vera_write_reg(unsigned char reg, unsigned char value) {
    APP_MMIO8(app_vera_mmio_base + reg) = value;
}

#if !defined(APP_VERA_TRANSFER_ONLY) || defined(APP_VERA_READ)
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    return APP_MMIO8(APP_VERA_BASE + reg);
}
#endif
#endif
