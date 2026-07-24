#include "block_device_internal.h"

#define BLOCK_DEVICE_WRITE_ATTEMPTS 3

block_device_status_t block_device_write(unsigned int lba, const unsigned char* buffer) {
    sd_spi_status_t status;
    unsigned char attempt;

    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
        vera_sd_driver_t* driver = &block_device_vera_driver;
        if (driver->write_reg == 0 || driver->read_reg == 0 || !driver->initialized) {
            return BD_ERR_IO;
        }
        for (attempt = 0; attempt < BLOCK_DEVICE_WRITE_ATTEMPTS; attempt++) {
            status = vera_sd_write_block(driver, lba, buffer);
            if (status == SD_SPI_OK) {
                return BD_OK;
            }
        }
        return block_device_status_from_sd(status);
    }

    (void)lba;
    (void)buffer;
    (void)attempt;
    return BD_ERR_MEDIA;
}
