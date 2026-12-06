#include "driver_vera_sd_internal.h"

#if defined(_Z80)
unsigned char z80_vera_sd_write_data_block(const unsigned char* buffer) __z88dk_fastcall;
#endif
#if defined(_6502)
unsigned char __fastcall__ mos6502_vera_sd_write_data_block(const unsigned char* buffer);
#endif

sd_spi_status_t vera_sd_write_block(vera_sd_driver_t* driver,
                                    unsigned int lba,
                                    const unsigned char* buffer) {
    unsigned long arg;
    unsigned char r1;
    unsigned char response;
#if !defined(_Z80) && !defined(_6502)
    unsigned int i;
#endif

    if (!driver->initialized) {
        driver->last_status = SD_SPI_ERR_R1;
        return driver->last_status;
    }
    driver->last_token = 0xFF;
    driver->last_status = SD_SPI_OK;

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
#if defined(_Z80)
    if (!z80_vera_sd_write_data_block(buffer)) {
        vera_sd_deselect(driver);
        driver->last_status = SD_SPI_ERR_TIMEOUT;
        return driver->last_status;
    }
#elif defined(_6502)
    if (!mos6502_vera_sd_write_data_block(buffer)) {
        vera_sd_deselect(driver);
        driver->last_status = SD_SPI_ERR_TIMEOUT;
        return driver->last_status;
    }
#else
    for (i = 0; i < 512; i++) {
        (void)vera_sd_transfer(driver, buffer[i]);
        if (driver->last_status == SD_SPI_ERR_TIMEOUT) break;
    }
#endif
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
    return driver->last_status;
}
