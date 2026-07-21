#ifndef DRIVER_VERA_SD_H
#define DRIVER_VERA_SD_H

#include "sd_spi.h"

typedef struct {
    void* context;
    void (*write_reg)(void* context, unsigned char reg, unsigned char value);
    unsigned char (*read_reg)(void* context, unsigned char reg);

    unsigned char initialized;
    unsigned char high_capacity;
    sd_spi_status_t last_status;
    unsigned char last_cmd;
    unsigned char last_r1;
    unsigned char last_token;
    unsigned char ctrl_shadow;
} vera_sd_driver_t;

void vera_sd_driver_init(vera_sd_driver_t* driver,
                         void* context,
                         void (*write_reg)(void* context, unsigned char reg, unsigned char value),
                         unsigned char (*read_reg)(void* context, unsigned char reg));

void vera_sd_reset(vera_sd_driver_t* driver);
sd_spi_status_t vera_sd_init_card(vera_sd_driver_t* driver);
sd_spi_status_t vera_sd_read_block(vera_sd_driver_t* driver,
                                   unsigned int lba,
                                   unsigned char* buffer);
sd_spi_status_t vera_sd_write_block(vera_sd_driver_t* driver,
                                    unsigned int lba,
                                    const unsigned char* buffer);

#endif
