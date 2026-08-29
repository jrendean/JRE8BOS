#ifndef DRIVER_16550_H
#define DRIVER_16550_H

#define UART16550_REG_DATA 0
#define UART16550_REG_IER 1
#define UART16550_REG_FCR 2
#define UART16550_REG_LCR 3
#define UART16550_REG_MCR 4
#define UART16550_REG_LSR 5

#define UART16550_LCR_DLAB 0x80
#define UART16550_FCR_ENABLE 0x01
#define UART16550_FCR_CLEAR_RX 0x02
#define UART16550_FCR_CLEAR_TX 0x04
#define UART16550_LSR_RX_READY 0x01
#define UART16550_LSR_TX_EMPTY 0x20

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

#define uart16550_has_rx(driver) ((unsigned char)((uart16550_read_register((driver), UART16550_REG_LSR) & UART16550_LSR_RX_READY) != 0))

#endif
