#ifndef BLOCK_DEVICE_INTERNAL_H
#define BLOCK_DEVICE_INTERNAL_H

#include "block_device.h"
#include "driver_vera_sd.h"

extern block_device_backend_t block_device_backend;
extern vera_sd_driver_t block_device_vera_driver;

block_device_status_t block_device_status_from_sd(sd_spi_status_t status);

#endif
