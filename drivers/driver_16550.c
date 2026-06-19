#include "driver_16550.h"

#define UART16550_REG_DATA 0
#define UART16550_REG_IER 1
#define UART16550_REG_LCR 3
#define UART16550_REG_MCR 4
#define UART16550_REG_LSR 5

#define UART16550_LCR_DLAB 0x80
#define UART16550_LSR_RX_READY 0x01
#define UART16550_LSR_TX_EMPTY 0x20

unsigned char uart16550_read_register(uart16550_driver_t* driver, unsigned char reg) {
    return driver->read(driver->context, reg);
}

void uart16550_write_register(uart16550_driver_t* driver, unsigned char reg, unsigned char value) {
    driver->write(driver->context, reg, value);
}

void uart16550_set_bits(uart16550_driver_t* driver, unsigned char reg, unsigned char mask) {
    unsigned char value = uart16550_read_register(driver, reg);

    uart16550_write_register(driver, reg, (unsigned char)(value | mask));
}

void uart16550_clear_bits(uart16550_driver_t* driver, unsigned char reg, unsigned char mask) {
    unsigned char value = uart16550_read_register(driver, reg);

    uart16550_write_register(driver, reg, (unsigned char)(value & (unsigned char)~mask));
}

void uart16550_init(uart16550_driver_t* driver) {
    uart16550_write_register(driver, UART16550_REG_LCR, UART16550_LCR_DLAB);
    uart16550_write_register(driver, UART16550_REG_DATA, driver->divisor_lsb);
    uart16550_write_register(driver, UART16550_REG_IER, driver->divisor_msb);
    uart16550_write_register(driver, UART16550_REG_LCR, driver->line_control);
    uart16550_write_register(driver, UART16550_REG_MCR, driver->modem_control);
}

char uart16550_getc(uart16550_driver_t* driver) {
    while ((uart16550_read_register(driver, UART16550_REG_LSR) & UART16550_LSR_RX_READY) == 0) {
    }

    return (char)uart16550_read_register(driver, UART16550_REG_DATA);
}

void uart16550_putc(uart16550_driver_t* driver, char c) {
    while ((uart16550_read_register(driver, UART16550_REG_LSR) & UART16550_LSR_TX_EMPTY) == 0) {
    }

    uart16550_write_register(driver, UART16550_REG_DATA, (unsigned char)c);
}
