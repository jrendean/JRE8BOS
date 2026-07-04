#include "block_device.h"
#include "sd_spi.h"

#if !defined(_Z80)

unsigned char block_device_set_backend(block_device_backend_t backend) {
    return backend == BLOCK_DEVICE_BACKEND_SD_SPI;
}

block_device_backend_t block_device_get_backend(void) {
    return BLOCK_DEVICE_BACKEND_SD_SPI;
}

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

#else

#if defined(_Z80)
#include "driver_vera_sd.h"
#include "platform.h"
#define BLOCK_DEVICE_BACKEND_ADDR     0x8710U
#define BLOCK_DEVICE_VERA_DRIVER_ADDR 0x8700U
#endif

#if defined(_Z80)
static block_device_backend_t* block_device_backend_ptr(void) {
    return (block_device_backend_t*)(unsigned int)BLOCK_DEVICE_BACKEND_ADDR;
}
#define block_device_backend (*block_device_backend_ptr())
#else
static block_device_backend_t block_device_backend = BLOCK_DEVICE_BACKEND_SD_SPI;
#endif

#if defined(_Z80)
static vera_sd_driver_t* block_device_vera_driver_ptr(void) {
    return (vera_sd_driver_t*)(unsigned int)BLOCK_DEVICE_VERA_DRIVER_ADDR;
}

static void block_device_vera_write_reg(void* context, unsigned char reg, unsigned char value) {
    (void)context;
    platform_vera_write_reg(reg, value);
}

static unsigned char block_device_vera_read_reg(void* context, unsigned char reg) {
    (void)context;
    return platform_vera_read_reg(reg);
}
#endif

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
        block_device_backend = backend;
        return 1;
    }

    if (backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
#if defined(_Z80)
        vera_sd_driver_t* driver = block_device_vera_driver_ptr();
        vera_sd_driver_init(driver,
                    0,
                    block_device_vera_write_reg,
                    block_device_vera_read_reg);
        block_device_backend = backend;
        return 1;
#else
        return 0;
#endif
    }

    return 0;
}

block_device_backend_t block_device_get_backend(void) {
    return block_device_backend;
}

block_device_status_t block_device_init(void) {
    sd_spi_status_t status;

    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
#if defined(_Z80)
        vera_sd_driver_t* driver = block_device_vera_driver_ptr();
        if (driver->write_reg == 0 || driver->read_reg == 0) {
            return BD_ERR_IO;
        }
        if (driver->initialized) {
            return BD_OK;
        }
        status = vera_sd_init_card(driver);
        return block_device_status_from_sd(status);
#else
        return BD_ERR_IO;
#endif
    }

    status = sd_spi_init();
    return block_device_status_from_sd(status);
}

block_device_status_t block_device_read(unsigned int lba, unsigned char* buffer) {
    sd_spi_status_t status;

    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
#if defined(_Z80)
    vera_sd_driver_t* driver = block_device_vera_driver_ptr();
    if (driver->write_reg == 0 || driver->read_reg == 0 || !driver->initialized) {
            return BD_ERR_IO;
        }
    status = vera_sd_read_block(driver, lba, buffer);
        return block_device_status_from_sd(status);
#else
        return BD_ERR_IO;
#endif
    }

    status = sd_spi_read_block(lba, buffer);
    return block_device_status_from_sd(status);
}

unsigned char block_device_is_ready(void) {
#if defined(_Z80)
    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
        vera_sd_driver_t* driver = block_device_vera_driver_ptr();
        return (unsigned char)(driver->write_reg != 0 && driver->read_reg != 0 && driver->initialized);
    }
#endif
    return sd_spi_is_initialized();
}

#endif
