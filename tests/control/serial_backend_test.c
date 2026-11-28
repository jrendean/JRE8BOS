#include <assert.h>
#include <stdio.h>
#include "app_platform_serial.h"
#if defined(_Z80)
static unsigned char lsr, output, writes;
unsigned char z80_io_read_asm(unsigned char port) { assert(port==0x25); return lsr; }
void z80_io_write_asm(unsigned int packed) {
    assert((packed>>8)==0x20); output=(unsigned char)packed; ++writes;
}
#else
#define lsr (*((volatile unsigned char*)0xFE25))
#define output (*((volatile unsigned char*)0xFE20))
#endif
int main(void) {
    lsr=0x80; assert(!app_platform_serial_ready());
    lsr=0xA1; assert(app_platform_serial_ready());
    app_platform_serial_putc('x'); assert(output=='x' && lsr==0xA1);
#if defined(_Z80)
    assert(writes==1);
#endif
    puts("serial backend register test passed"); return 0;
}
