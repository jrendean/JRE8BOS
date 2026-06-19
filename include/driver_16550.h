#ifndef DRIVER_16550_H
#define DRIVER_16550_H

typedef unsigned char (*uart16550_read_fn)(void* context, unsigned char reg);
typedef void (*uart16550_write_fn)(void* context, unsigned char reg, unsigned char value);

typedef struct {
    void* context;
    uart16550_read_fn read;
    uart16550_write_fn write;
    unsigned char divisor_lsb;
    unsigned char divisor_msb;
    unsigned char line_control;
    unsigned char modem_control;
} uart16550_driver_t;

void uart16550_init(uart16550_driver_t* driver);
char uart16550_getc(uart16550_driver_t* driver);
void uart16550_putc(uart16550_driver_t* driver, char c);
unsigned char uart16550_read_register(uart16550_driver_t* driver, unsigned char reg);
void uart16550_write_register(uart16550_driver_t* driver, unsigned char reg, unsigned char value);
void uart16550_set_bits(uart16550_driver_t* driver, unsigned char reg, unsigned char mask);
void uart16550_clear_bits(uart16550_driver_t* driver, unsigned char reg, unsigned char mask);

#endif
