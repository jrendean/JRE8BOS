#include "app_common.h"

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define VIA1_PORTB 0xFE00
#define VIA1_DDRB  0xFE02
#define VIA2_PORTA 0xFE21
#define VIA2_DDRA  0xFE23
#define ACIA1_STATUS  0xFE41
#define ACIA1_CONTROL 0xFE43
#define VERA_BASE     0xFE60
#define VERA_SPI_CTRL 0x1F

static void app_diag_byte(const char* name, unsigned char value) {
    app_puts(name);
    app_putc('=');
    app_put_hex8(value);
    app_putc(' ');
}

void app_platform_dump_registers(void) {
    app_puts("6502 platform\n");
    app_diag_byte("V1B", MMIO8(VIA1_PORTB));
    app_diag_byte("D1B", MMIO8(VIA1_DDRB));
    app_diag_byte("V2A", MMIO8(VIA2_PORTA));
    app_diag_byte("D2A", MMIO8(VIA2_DDRA));
    app_putc('\n');
    app_diag_byte("ACIAS", MMIO8(ACIA1_STATUS));
    app_diag_byte("ACIAC", MMIO8(ACIA1_CONTROL));
    app_diag_byte("SPI", MMIO8(VERA_BASE + VERA_SPI_CTRL));
    app_putc('\n');
}
#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;

#define UART16550_BASE_PORT 0x20
#define UART16550_REG_LCR 3
#define UART16550_REG_MCR 4
#define LCD_PORT_A 0x40
#define SPI_PORT_B 0x41
#define SPI_PORT_C 0x42
#define VERA_BASE_PORT 0x60
#define VERA_SPI_CTRL 0x1F

static void app_diag_byte(const char* name, unsigned char value) {
    app_puts(name);
    app_putc('=');
    app_put_hex8(value);
    app_putc(' ');
}

void app_platform_dump_registers(void) {
    app_puts("Z80 platform\n");
    app_diag_byte("UART", UART16550_BASE_PORT);
    app_diag_byte("LCR", z80_io_read_asm(UART16550_BASE_PORT + UART16550_REG_LCR));
    app_diag_byte("MCR", z80_io_read_asm(UART16550_BASE_PORT + UART16550_REG_MCR));
    app_putc('\n');
    app_diag_byte("PA", z80_io_read_asm(LCD_PORT_A));
    app_diag_byte("PB", z80_io_read_asm(SPI_PORT_B));
    app_diag_byte("PC", z80_io_read_asm(SPI_PORT_C));
    app_diag_byte("SPI", z80_io_read_asm(VERA_BASE_PORT + VERA_SPI_CTRL));
    app_putc('\n');
}
#endif
