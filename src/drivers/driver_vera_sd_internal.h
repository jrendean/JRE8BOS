#ifndef DRIVER_VERA_SD_INTERNAL_H
#define DRIVER_VERA_SD_INTERNAL_H

#include "driver_vera_sd.h"

void vera_sd_set_autotx(vera_sd_driver_t* driver, unsigned char enable);
unsigned char vera_sd_transfer(vera_sd_driver_t* driver, unsigned char tx_byte);
unsigned char vera_sd_wait_ready(vera_sd_driver_t* driver, unsigned int attempts);
unsigned char vera_sd_select(vera_sd_driver_t* driver);
void vera_sd_deselect(vera_sd_driver_t* driver);
unsigned char vera_sd_cmd(vera_sd_driver_t* driver,
                          unsigned char cmd,
                          unsigned long arg,
                          unsigned char crc);

#endif
