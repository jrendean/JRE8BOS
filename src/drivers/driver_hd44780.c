#include "driver_hd44780.h"

static void hd44780_wait_ready(hd44780_driver_t* driver) {
    while (driver->read_status(driver->context) & 0x80) {
    }
}

static unsigned char hd44780_get_address(hd44780_driver_t* driver) {
    unsigned char status;

    do {
        status = driver->read_status(driver->context);
    } while (status & 0x80);

    return (unsigned char)(status & 0x7f);
}

static void hd44780_write_byte(hd44780_driver_t* driver,
                               unsigned char rs,
                               unsigned char value) {
    hd44780_wait_ready(driver);
    driver->write_nibble(driver->context, rs, (unsigned char)((value >> 4) & 0x0f));
    driver->write_nibble(driver->context, rs, (unsigned char)(value & 0x0f));
}

void hd44780_init(hd44780_driver_t* driver) {
    driver->init_bus(driver->context);

    driver->write_nibble(driver->context, 0, 0x03);
    driver->delay_long(driver->context);
    driver->write_nibble(driver->context, 0, 0x03);
    driver->delay_long(driver->context);
    driver->write_nibble(driver->context, 0, 0x03);
    driver->delay_long(driver->context);
    driver->write_nibble(driver->context, 0, 0x02);
    driver->delay_long(driver->context);

    hd44780_write_byte(driver, 0, 0x28);
    hd44780_write_byte(driver, 0, 0x0c);
    hd44780_write_byte(driver, 0, 0x01);
    hd44780_write_byte(driver, 0, 0x06);
}

void hd44780_clear(hd44780_driver_t* driver) {
    hd44780_write_byte(driver, 0, 0x01);
}

void hd44780_set_cursor(hd44780_driver_t* driver, unsigned char x, unsigned char y) {
    static const unsigned char row_offsets[] = { 0x00, 0x40, 0x14, 0x54 };
    unsigned char row = (unsigned char)(y & 0x03);
    unsigned char col = (unsigned char)(x & 0x3f);
    unsigned char ddram_address = (unsigned char)(row_offsets[row] + col);

    hd44780_write_byte(driver, 0, (unsigned char)(0x80 | ddram_address));
}

static void hd44780_wrap_if_needed(hd44780_driver_t* driver, unsigned char address_before_write) {
    if (address_before_write == 0x13) {
        hd44780_set_cursor(driver, 0, 1);
    } else if (address_before_write == 0x53) {
        hd44780_set_cursor(driver, 0, 2);
    } else if (address_before_write == 0x27) {
        hd44780_set_cursor(driver, 0, 3);
    } else if (address_before_write == 0x67) {
        hd44780_set_cursor(driver, 0, 0);
    }
}

void hd44780_putc(hd44780_driver_t* driver, char c) {
    unsigned char address_before_write = hd44780_get_address(driver);

    hd44780_write_byte(driver, 1, (unsigned char)c);
    hd44780_wrap_if_needed(driver, address_before_write);
}

void hd44780_puts(hd44780_driver_t* driver, const char* s) {
    while (*s) {
        hd44780_putc(driver, *s++);
    }
}
