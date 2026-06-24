#include "block_device.h"
#include "sd_spi.h"

block_device_status_t block_device_init(void) {
    sd_spi_status_t status = sd_spi_init();
    
    switch (status) {
        case SD_SPI_OK:
            return BD_OK;
        case SD_SPI_ERR_NO_CARD:
            return BD_ERR_MEDIA;
        case SD_SPI_ERR_TIMEOUT:
            return BD_ERR_TIMEOUT;
        default:
            return BD_ERR_IO;
    }
}

block_device_status_t block_device_read(unsigned int lba, unsigned char* buffer) {
    sd_spi_status_t status = sd_spi_read_block(lba, buffer);
    
    switch (status) {
        case SD_SPI_OK:
            return BD_OK;
        case SD_SPI_ERR_NO_CARD:
            return BD_ERR_MEDIA;
        case SD_SPI_ERR_TIMEOUT:
            return BD_ERR_TIMEOUT;
        default:
            return BD_ERR_IO;
    }
}

unsigned char block_device_is_ready(void) {
    return sd_spi_is_initialized();
}
