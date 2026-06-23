#include "driver_hd44780.h"

static void hd44780_wait_ready(hd44780_driver_t* driver) {
    while (driver->is_busy(driver->context)) {
    }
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
    unsigned char col = (unsigned char)(x & 0x3F);
    unsigned char ddram_address = (unsigned char)(row_offsets[row] + col);

    hd44780_write_byte(driver, 0, (unsigned char)(0x80 | ddram_address));
}

void hd44780_putc(hd44780_driver_t* driver, char c) {
    hd44780_write_byte(driver, 1, (unsigned char)c);
}

void hd44780_puts(hd44780_driver_t* driver, const char* s) {
    while (*s) {
        hd44780_putc(driver, *s++);
    }
}
