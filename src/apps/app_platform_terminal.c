#include "app_terminal.h"
#ifdef _Z80
unsigned char z80_io_read_asm(unsigned char) __z88dk_fastcall;
void z80_io_write_asm(unsigned int) __z88dk_fastcall;
void app_terminal_serial(char c) {
    unsigned int budget=65535U;
    while(!(z80_io_read_asm(0x25)&0x20) && --budget) {}
    if(budget) z80_io_write_asm(0x2000U|(unsigned char)c);
}
#else
void app_terminal_serial(char c) {
    unsigned int budget=65535U;
    while(!(*(volatile unsigned char*)0xFE25&0x20) && --budget) {}
    if(budget) *(volatile unsigned char*)0xFE20=(unsigned char)c;
}
#endif
