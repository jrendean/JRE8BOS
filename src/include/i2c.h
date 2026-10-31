#ifndef I2C_H
#define I2C_H

typedef enum {
    I2C_OK = 0,
    I2C_ERR_TIMEOUT,
    I2C_ERR_BUS,
    I2C_ERR_NACK
} i2c_status_t;

typedef struct {
    void* context;
    void (*scl_drive_low)(void* context);
    void (*scl_release)(void* context);
    void (*sda_drive_low)(void* context);
    void (*sda_release)(void* context);
    unsigned char (*scl_read)(void* context);
    unsigned char (*sda_read)(void* context);
    void (*delay)(void* context);
} i2c_bus_t;

i2c_status_t i2c_init(i2c_bus_t* bus);
i2c_status_t i2c_recover(i2c_bus_t* bus);
i2c_status_t i2c_start(i2c_bus_t* bus);
i2c_status_t i2c_restart(i2c_bus_t* bus);
i2c_status_t i2c_stop(i2c_bus_t* bus);
i2c_status_t i2c_write_byte(i2c_bus_t* bus, unsigned char value);
i2c_status_t i2c_read_byte(i2c_bus_t* bus, unsigned char* value, unsigned char ack);

#endif
