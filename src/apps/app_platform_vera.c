#include "app_platform_vera.h"

#if defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define APP_VERA_BASE 0x60

void app_platform_vera_write_reg(unsigned char reg, unsigned char value) {
    z80_io_write_asm(((unsigned int)(APP_VERA_BASE + reg) << 8) | value);
}

unsigned char app_platform_vera_read_reg(unsigned char reg) {
    return z80_io_read_asm((unsigned char)(APP_VERA_BASE + reg));
}
#else
#define APP_VERA_BASE 0xFE60
#define APP_MMIO8(address) (*((volatile unsigned char*)(address)))

/* Keep the full address runtime-valued. cc65 otherwise emits STA $FE60,X;
 * indexed-store bus reads can advance DATA0 before its intended write on
 * affected 6502 variants. Match the resident driver's unindexed STA (ptr). */
static volatile unsigned int app_vera_mmio_base = APP_VERA_BASE;

void app_platform_vera_write_reg(unsigned char reg, unsigned char value) {
    APP_MMIO8(app_vera_mmio_base + reg) = value;
}

unsigned char app_platform_vera_read_reg(unsigned char reg) {
    return APP_MMIO8(APP_VERA_BASE + reg);
}
#endif
