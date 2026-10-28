#include "app_common.h"

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define UART16550_BASE 0xFE20
#define UART16550_LCR  3
#define UART16550_MCR  4
#define PPI8255_1_BASE 0xFE40
#define PPI8255_2_BASE 0xFE50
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
    app_diag_byte("UART", UART16550_BASE & 0xFF);
    app_diag_byte("LCR", MMIO8(UART16550_BASE + UART16550_LCR));
    app_diag_byte("MCR", MMIO8(UART16550_BASE + UART16550_MCR));
    app_diag_byte("SPI", MMIO8(VERA_BASE + VERA_SPI_CTRL));
    app_putc('\n');
    app_puts("PPI1 ");
    app_diag_byte("PA", MMIO8(PPI8255_1_BASE + 0));
    app_diag_byte("PB", MMIO8(PPI8255_1_BASE + 1));
    app_diag_byte("PC", MMIO8(PPI8255_1_BASE + 2));
    app_putc('\n');
    app_puts("PPI2 ");
    app_diag_byte("PA", MMIO8(PPI8255_2_BASE + 0));
    app_diag_byte("PB", MMIO8(PPI8255_2_BASE + 1));
    app_diag_byte("PC", MMIO8(PPI8255_2_BASE + 2));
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
