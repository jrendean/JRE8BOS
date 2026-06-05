#include "hal.h"

// Forward declarations of assembly routines
void __fastcall__ terminal_init_asm(void);
char __fastcall__ terminal_getc_asm(void);
void __fastcall__ terminal_putc_asm(char c);
void __fastcall__ capture_registers_asm(void);

extern unsigned char mos6502_reg_a;
extern unsigned char mos6502_reg_x;
extern unsigned char mos6502_reg_y;
extern unsigned char mos6502_reg_p;
extern unsigned char mos6502_reg_sp;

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

static void terminal_dump_byte(const char* name, unsigned char value) {
    terminal_puts_raw(name);
    terminal_putc('=');
    terminal_put_hex8(value);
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

    terminal_puts_raw("\r\n6502 registers\r\n");
    terminal_dump_byte("A", mos6502_reg_a);
    terminal_dump_byte("X", mos6502_reg_x);
    terminal_dump_byte("Y", mos6502_reg_y);
    terminal_dump_byte("P", mos6502_reg_p);
    terminal_dump_byte("SP", mos6502_reg_sp);
    terminal_puts_raw("\r\n");
}

void system_run_program(unsigned int address) {
    void (*program)(void) = (void (*)(void))address;

    program();
}
