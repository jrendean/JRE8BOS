#include "hal.h"

void terminal_init_asm(void);
char terminal_getc_asm(void);
void terminal_putc_asm(char c);
void capture_registers_asm(void);

extern unsigned int z80_reg_af;
extern unsigned int z80_reg_bc;
extern unsigned int z80_reg_de;
extern unsigned int z80_reg_hl;
extern unsigned int z80_reg_ix;
extern unsigned int z80_reg_iy;
extern unsigned int z80_reg_sp;
extern unsigned int z80_reg_af_alt;
extern unsigned int z80_reg_bc_alt;
extern unsigned int z80_reg_de_alt;
extern unsigned int z80_reg_hl_alt;
extern unsigned char z80_reg_i;
extern unsigned char z80_reg_r;

static void terminal_puts_raw(const char* s) {
    while (*s) {
        terminal_putc(*s++);
    }
}

static void terminal_put_hex_nibble(unsigned char value) {
    value &= 0x0f;
    terminal_putc(value < 10 ? '0' + value : 'A' + value - 10);
}

static void terminal_put_hex8(unsigned char value) {
    terminal_put_hex_nibble(value >> 4);
    terminal_put_hex_nibble(value);
}

static void terminal_put_hex16(unsigned int value) {
    terminal_put_hex8((unsigned char)(value >> 8));
    terminal_put_hex8((unsigned char)value);
}

static void terminal_dump_pair(const char* name, unsigned int value) {
    terminal_puts_raw(name);
    terminal_putc('=');
    terminal_put_hex16(value);
    terminal_putc(' ');
}

void terminal_init(void) {
    terminal_init_asm();
}

char terminal_getc(void) {
    return terminal_getc_asm();
}

void terminal_putc(char c) {
    terminal_putc_asm(c);
}

void terminal_dump_registers(void) {
    capture_registers_asm();

    terminal_puts_raw("\r\nZ80 registers\r\n");
    terminal_dump_pair("AF", z80_reg_af);
    terminal_dump_pair("BC", z80_reg_bc);
    terminal_dump_pair("DE", z80_reg_de);
    terminal_dump_pair("HL", z80_reg_hl);
    terminal_puts_raw("\r\n");

    terminal_dump_pair("IX", z80_reg_ix);
    terminal_dump_pair("IY", z80_reg_iy);
    terminal_dump_pair("SP", z80_reg_sp);
    terminal_puts_raw("I=");
    terminal_put_hex8(z80_reg_i);
    terminal_putc(' ');
    terminal_puts_raw("R=");
    terminal_put_hex8(z80_reg_r);
    terminal_puts_raw("\r\n");

    terminal_dump_pair("AF'", z80_reg_af_alt);
    terminal_dump_pair("BC'", z80_reg_bc_alt);
    terminal_dump_pair("DE'", z80_reg_de_alt);
    terminal_dump_pair("HL'", z80_reg_hl_alt);
    terminal_puts_raw("\r\n");
}

void system_run_program(unsigned int address) {
    void (*program)(void) = (void (*)(void))address;

    program();
}
