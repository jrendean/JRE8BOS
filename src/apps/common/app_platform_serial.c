#include "app_platform_serial.h"
#if defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int packed) __z88dk_fastcall;
unsigned char app_platform_serial_ready(void) { return z80_io_read_asm(0x25) & 0x20; }
void app_platform_serial_putc(unsigned char value) { z80_io_write_asm(0x2000u | value); }
#elif defined(_6502)
unsigned char app_platform_serial_ready(void) {
    return *((volatile unsigned char*)0xFE25) & 0x20;
}
void app_platform_serial_putc(unsigned char value) { *((volatile unsigned char*)0xFE20) = value; }
#endif
