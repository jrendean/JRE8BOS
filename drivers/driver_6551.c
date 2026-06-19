#include "driver_6551.h"

#define ACIA6551_REG_DATA 0
#define ACIA6551_REG_STATUS 1
#define ACIA6551_REG_COMMAND 2
#define ACIA6551_REG_CONTROL 3

#define ACIA6551_STATUS_TX_EMPTY 0x10
#define ACIA6551_STATUS_RX_FULL 0x08

unsigned char acia6551_read_register(acia6551_driver_t* driver, unsigned char reg) {
    return driver->read(driver->context, reg);
}

void acia6551_write_register(acia6551_driver_t* driver, unsigned char reg, unsigned char value) {
    driver->write(driver->context, reg, value);
}

void acia6551_init(acia6551_driver_t* driver) {
    acia6551_write_register(driver, ACIA6551_REG_COMMAND, driver->command);
    acia6551_write_register(driver, ACIA6551_REG_CONTROL, driver->control);
}

char acia6551_getc(acia6551_driver_t* driver) {
    while ((acia6551_read_register(driver, ACIA6551_REG_STATUS) & ACIA6551_STATUS_RX_FULL) == 0) {
    }

    return (char)acia6551_read_register(driver, ACIA6551_REG_DATA);
}

void acia6551_putc(acia6551_driver_t* driver, char c) {
    while ((acia6551_read_register(driver, ACIA6551_REG_STATUS) & ACIA6551_STATUS_TX_EMPTY) == 0) {
    }

    acia6551_write_register(driver, ACIA6551_REG_DATA, (unsigned char)c);
}
