#include "platform.h"

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define VERA_BASE 0xFE60

/* Prevent constant-base indexed stores to side-effecting VERA data ports. */
static volatile unsigned int vera_mmio_base = VERA_BASE;

void platform_vera_write_reg(unsigned char reg, unsigned char value) {
    MMIO8(vera_mmio_base + reg) = value;
}

unsigned char platform_vera_read_reg(unsigned char reg) {
    return MMIO8(VERA_BASE + reg);
}

void platform_vera_write_data0_seq(const unsigned char* data, unsigned int length) {
    volatile unsigned char* data0 = (volatile unsigned char*)(VERA_BASE + 0x03);
    unsigned int i;

    for (i = 0; i < length; i++) {
        *data0 = data[i];
    }
}
#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define VERA_BASE_PORT 0x60

void platform_vera_write_reg(unsigned char reg, unsigned char value) {
    z80_io_write_asm(((unsigned int)(VERA_BASE_PORT + reg) << 8) | value);
}

unsigned char platform_vera_read_reg(unsigned char reg) {
    return z80_io_read_asm((unsigned char)(VERA_BASE_PORT + reg));
}

void platform_vera_write_data0_seq(const unsigned char* data, unsigned int length) {
    unsigned int port_base = ((unsigned int)(VERA_BASE_PORT + 0x03) << 8);
    unsigned int i;

    for (i = 0; i < length; i++) {
        z80_io_write_asm(port_base | data[i]);
    }
}
#endif
