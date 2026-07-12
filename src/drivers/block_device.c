#include "block_device.h"
#if !defined(ROM_MINIMAL)
#include "sd_spi.h"
#endif
#include "bios.h"
#include "platform.h"
#include "driver_vera_sd.h"

static block_device_backend_t block_device_backend;
static vera_sd_driver_t block_device_vera_driver;

static void block_device_vera_write_reg(void* context, unsigned char reg, unsigned char value) {
    (void)context;
    bios_vera_write_reg(reg, value);
}

static unsigned char block_device_vera_read_reg(void* context, unsigned char reg) {
    (void)context;
    return bios_vera_read_reg(reg);
}

#define BLOCK_DEVICE_INIT_ATTEMPTS 3
#define BLOCK_DEVICE_READ_ATTEMPTS 3

static block_device_status_t block_device_status_from_sd(sd_spi_status_t status) {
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

unsigned char block_device_set_backend(block_device_backend_t backend) {
    if (backend == BLOCK_DEVICE_BACKEND_SD_SPI) {
#if defined(ROM_MINIMAL)
        return 0;
#else
        if (!bios_spi_select_bus(PLATFORM_SPI_BUS_GPIO)) {
            return 0;
        }
        sd_spi_reset();
        block_device_backend = backend;
        return 1;
#endif
    }

    if (backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
        vera_sd_driver_init(&block_device_vera_driver,
                    0,
                    block_device_vera_write_reg,
                    block_device_vera_read_reg);
        block_device_backend = backend;
        return 1;
    }

    return 0;
}

block_device_backend_t block_device_get_backend(void) {
    return block_device_backend;
}

block_device_status_t block_device_init(void) {
    sd_spi_status_t status;
    unsigned char attempt;

    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
        vera_sd_driver_t* driver = &block_device_vera_driver;
        if (driver->write_reg == 0 || driver->read_reg == 0) {
            return BD_ERR_IO;
        }
        if (driver->initialized) {
            return BD_OK;
        }
        for (attempt = 0; attempt < BLOCK_DEVICE_INIT_ATTEMPTS; attempt++) {
            status = vera_sd_init_card(driver);
            if (status == SD_SPI_OK) {
                return BD_OK;
            }
        }
        return block_device_status_from_sd(status);
    }

#if defined(ROM_MINIMAL)
    return BD_ERR_MEDIA;
#else
    for (attempt = 0; attempt < BLOCK_DEVICE_INIT_ATTEMPTS; attempt++) {
        status = sd_spi_init();
        if (status == SD_SPI_OK) {
            return BD_OK;
        }
    }
    return block_device_status_from_sd(status);
#endif
}

block_device_status_t block_device_read(unsigned int lba, unsigned char* buffer) {
    sd_spi_status_t status;
    unsigned char attempt;

    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
        vera_sd_driver_t* driver = &block_device_vera_driver;
        if (driver->write_reg == 0 || driver->read_reg == 0 || !driver->initialized) {
            return BD_ERR_IO;
        }
        for (attempt = 0; attempt < BLOCK_DEVICE_READ_ATTEMPTS; attempt++) {
            status = vera_sd_read_block(driver, lba, buffer);
            if (status == SD_SPI_OK) {
                return BD_OK;
            }
        }
        return block_device_status_from_sd(status);
    }

#if defined(ROM_MINIMAL)
    (void)lba;
    (void)buffer;
    return BD_ERR_MEDIA;
#else
    for (attempt = 0; attempt < BLOCK_DEVICE_READ_ATTEMPTS; attempt++) {
        status = sd_spi_read_block(lba, buffer);
        if (status == SD_SPI_OK) {
            return BD_OK;
        }
    }
    return block_device_status_from_sd(status);
#endif
}

unsigned char block_device_is_ready(void) {
    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
        vera_sd_driver_t* driver = &block_device_vera_driver;
        return (unsigned char)(driver->write_reg != 0 && driver->read_reg != 0 && driver->initialized);
    }
#if defined(ROM_MINIMAL)
    return 0;
#else
    return sd_spi_is_initialized();
#endif
}
