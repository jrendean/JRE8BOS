#ifndef DRIVER_6551_H
#define DRIVER_6551_H

#define ACIA6551_REG_DATA 0
#define ACIA6551_REG_STATUS 1
#define ACIA6551_REG_COMMAND 2
#define ACIA6551_REG_CONTROL 3

#define ACIA6551_STATUS_TX_EMPTY 0x10
#define ACIA6551_STATUS_RX_FULL 0x08

typedef unsigned char (*acia6551_read_fn)(void* context, unsigned char reg);
typedef void (*acia6551_write_fn)(void* context, unsigned char reg, unsigned char value);

typedef struct {
    void* context;
    acia6551_read_fn read;
    acia6551_write_fn write;
    unsigned char command;
    unsigned char control;
} acia6551_driver_t;

void acia6551_init(acia6551_driver_t* driver);
char acia6551_getc(acia6551_driver_t* driver);
void acia6551_putc(acia6551_driver_t* driver, char c);
unsigned char acia6551_read_register(acia6551_driver_t* driver, unsigned char reg);
void acia6551_write_register(acia6551_driver_t* driver, unsigned char reg, unsigned char value);

#define acia6551_has_rx(driver) ((unsigned char)((acia6551_read_register((driver), ACIA6551_REG_STATUS) & ACIA6551_STATUS_RX_FULL) != 0))

#endif
