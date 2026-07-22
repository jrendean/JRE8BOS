#include "block_device.h"

#include "boot_services.h"
#include "platform.h"
#include "driver_vera_sd.h"

#if defined(_6502) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#pragma bss-name(push, "HIGHBSS")
#endif

static block_device_backend_t block_device_backend;
static vera_sd_driver_t block_device_vera_driver;

#if defined(_6502) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#pragma bss-name(pop)
#endif

static void block_device_vera_write_reg(void* context, unsigned char reg, unsigned char value) {
    (void)context;
    boot_vera_write_reg(reg, value);
}

static unsigned char block_device_vera_read_reg(void* context, unsigned char reg) {
    (void)context;
    return boot_vera_read_reg(reg);
}

#define BLOCK_DEVICE_INIT_ATTEMPTS 3
#define BLOCK_DEVICE_READ_ATTEMPTS 3
#define BLOCK_DEVICE_WRITE_ATTEMPTS 3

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
    if (backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
#if defined(JRE8BOS_STAGE0)
        block_device_vera_driver.context = 0;
        block_device_vera_driver.write_reg = block_device_vera_write_reg;
        block_device_vera_driver.read_reg = block_device_vera_read_reg;
        block_device_vera_driver.initialized = 0;
        block_device_vera_driver.high_capacity = 0;
        block_device_vera_driver.last_status = SD_SPI_OK;
        block_device_vera_driver.last_cmd = 0xFF;
        block_device_vera_driver.last_r1 = 0xFF;
        block_device_vera_driver.last_token = 0xFF;
        block_device_vera_driver.ctrl_shadow = 0;
#else
        vera_sd_driver_init(&block_device_vera_driver,
                    0,
                    block_device_vera_write_reg,
                    block_device_vera_read_reg);
#endif
        block_device_backend = backend;
        return 1;
    }

    (void)backend;
    return 0;
}

void block_device_assume_ready(unsigned char high_capacity) {
    block_device_vera_driver.initialized = 1;
    block_device_vera_driver.high_capacity = (unsigned char)(high_capacity != 0);
}

unsigned char block_device_is_high_capacity(void) {
    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
        return block_device_vera_driver.high_capacity;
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

    (void)attempt;
    return BD_ERR_MEDIA;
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

    (void)lba;
    (void)buffer;
    (void)attempt;
    return BD_ERR_MEDIA;
}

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

unsigned char block_device_is_ready(void) {
    if (block_device_backend == BLOCK_DEVICE_BACKEND_VERA_SD) {
        vera_sd_driver_t* driver = &block_device_vera_driver;
        return (unsigned char)(driver->write_reg != 0 && driver->read_reg != 0 && driver->initialized);
    }
    return 0;
}
