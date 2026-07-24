#include "driver_vera_sd_internal.h"

sd_spi_status_t vera_sd_write_block(vera_sd_driver_t* driver,
                                    unsigned int lba,
                                    const unsigned char* buffer) {
    unsigned long arg;
    unsigned char r1;
    unsigned char response;
    unsigned int i;

    if (!driver->initialized) {
        driver->last_status = SD_SPI_ERR_R1;
        return driver->last_status;
    }
    driver->last_token = 0xFF;

    vera_sd_set_autotx(driver, 0);

    arg = (unsigned long)lba;
    if (!driver->high_capacity) {
        arg <<= 9;
    }

    if (!vera_sd_select(driver)) {
        return driver->last_status;
    }

    r1 = vera_sd_cmd(driver, 24, arg, 0x01);
    if (r1 != 0x00) {
        vera_sd_deselect(driver);
        driver->last_status = (r1 == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_R1;
        return driver->last_status;
    }

    (void)vera_sd_transfer(driver, 0xFE);
    for (i = 0; i < 512; i++) {
        (void)vera_sd_transfer(driver, buffer[i]);
    }
    (void)vera_sd_transfer(driver, 0xFF);
    (void)vera_sd_transfer(driver, 0xFF);

    response = vera_sd_transfer(driver, 0xFF);
    driver->last_token = response;
    if ((response & 0x1F) != 0x05) {
        vera_sd_deselect(driver);
        driver->last_status = SD_SPI_ERR_TOKEN;
        return driver->last_status;
    }

    if (!vera_sd_wait_ready(driver, 65535U)) {
        vera_sd_deselect(driver);
        return driver->last_status;
    }

    vera_sd_deselect(driver);
    driver->last_status = SD_SPI_OK;
    return driver->last_status;
}
