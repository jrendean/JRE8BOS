#ifndef DRIVER_HD44780_H
#define DRIVER_HD44780_H

typedef void (*hd44780_init_bus_fn)(void* context);
typedef void (*hd44780_write_nibble_fn)(void* context, unsigned char rs, unsigned char nibble);
typedef unsigned char (*hd44780_read_status_fn)(void* context);
typedef void (*hd44780_delay_fn)(void* context);

typedef struct {
    void* context;
    hd44780_init_bus_fn init_bus;
    hd44780_write_nibble_fn write_nibble;
    hd44780_read_status_fn read_status;
    hd44780_delay_fn delay_long;
} hd44780_driver_t;

void hd44780_init(hd44780_driver_t* driver);
void hd44780_clear(hd44780_driver_t* driver);
void hd44780_set_cursor(hd44780_driver_t* driver, unsigned char x, unsigned char y);
void hd44780_putc(hd44780_driver_t* driver, char c);
void hd44780_puts(hd44780_driver_t* driver, const char* s);

#endif
