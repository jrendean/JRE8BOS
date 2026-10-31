#include "driver_input_adapter.h"

#define PPI8255_PORT_B  1
#define PPI8255_PORT_C  2
#define PPI8255_CONTROL 3

#define PPI8255_LCD_ADAPTER_MODE 0x81
#define INPUT_ADAPTER_LATCH 0x10
#define INPUT_ADAPTER_CLOCK 0x20
#define INPUT_ADAPTER_DATA  0x01
#define INPUT_ADAPTER_READY 0x02
#define I2C_RELEASE_LINES   0x03
#define INPUT_ADAPTER_DELAY_READS 32

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define PPI8255_BASE 0xFE40

static unsigned char ppi_read(unsigned char reg) {
    return MMIO8(PPI8255_BASE + reg);
}

static void ppi_write(unsigned char reg, unsigned char value) {
    MMIO8(PPI8255_BASE + reg) = value;
}
#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define PPI8255_BASE 0x40

static unsigned char ppi_read(unsigned char reg) {
    return z80_io_read_asm((unsigned char)(PPI8255_BASE + reg));
}

static void ppi_write(unsigned char reg, unsigned char value) {
    z80_io_write_asm(((unsigned int)(PPI8255_BASE + reg) << 8) | value);
}
#endif

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(push, "HIGHBSS")
#endif
static unsigned char input_adapter_port_b_shadow;
#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif

static void input_adapter_delay(void) {
    unsigned char delay;

    for (delay = 0; delay < INPUT_ADAPTER_DELAY_READS; delay++) {
        (void)ppi_read(PPI8255_PORT_C);
    }
}

static void input_adapter_commit(void) {
    ppi_write(PPI8255_PORT_B, input_adapter_port_b_shadow);
}

static void input_adapter_set_line(unsigned char mask, unsigned char high) {
    if (high) {
        input_adapter_port_b_shadow |= mask;
    } else {
        input_adapter_port_b_shadow &= (unsigned char)~mask;
    }
    input_adapter_commit();
}

static unsigned char input_adapter_read_byte(void) {
    unsigned char bit;
    unsigned char value = 0;
    unsigned char mask = 1;

    for (bit = 0; bit < 8; bit++) {
        if (input_adapter_read_data_line()) {
            value = (unsigned char)(value | mask);
        }
        input_adapter_set_line(INPUT_ADAPTER_CLOCK, 1);
        input_adapter_delay();
        input_adapter_set_line(INPUT_ADAPTER_CLOCK, 0);
        input_adapter_delay();
        mask = (unsigned char)(mask << 1);
    }
    return value;
}

void input_adapter_init(void) {
    ppi_write(PPI8255_CONTROL, PPI8255_LCD_ADAPTER_MODE);
    input_adapter_port_b_shadow = ppi_read(PPI8255_PORT_B);
    input_adapter_port_b_shadow &=
        (unsigned char)~(INPUT_ADAPTER_LATCH | INPUT_ADAPTER_CLOCK);
    input_adapter_port_b_shadow |= I2C_RELEASE_LINES;
    input_adapter_commit();
}

unsigned char input_adapter_ready(void) {
    return (unsigned char)((ppi_read(PPI8255_PORT_C) & INPUT_ADAPTER_READY) != 0);
}

unsigned char input_adapter_read_data_line(void) {
    return (unsigned char)((ppi_read(PPI8255_PORT_C) & INPUT_ADAPTER_DATA) != 0);
}

void input_adapter_read_message(input_adapter_message_t* message) {
    unsigned char delay;

    input_adapter_set_line(INPUT_ADAPTER_LATCH, 1);
    for (delay = 0; delay < 8; delay++) {
        input_adapter_delay();
    }
    message->type = input_adapter_read_byte();
    message->device = input_adapter_read_byte();
    message->value_lo = input_adapter_read_byte();
    message->value_hi = input_adapter_read_byte();
    input_adapter_set_line(INPUT_ADAPTER_LATCH, 0);
    input_adapter_delay();
}
