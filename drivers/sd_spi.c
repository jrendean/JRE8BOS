#include "sd_spi.h"
#include "platform.h"

#define SD_R1_IDLE 0x01
#define SD_R1_READY 0x00

static unsigned char sd_initialized;
static unsigned char sd_high_capacity;
static sd_spi_status_t sd_last_status;
static unsigned char sd_last_cmd_value;
static unsigned char sd_last_r1_value;
static unsigned char sd_last_token_value;

static unsigned char sd_get_initialized(void) {
    return sd_initialized;
}

static void sd_set_initialized(unsigned char value) {
    sd_initialized = value;
}

static unsigned char sd_get_high_capacity(void) {
    return sd_high_capacity;
}

static void sd_set_high_capacity(unsigned char value) {
    sd_high_capacity = value;
}

static sd_spi_status_t sd_get_last_status(void) {
    return sd_last_status;
}

static void sd_set_last_status(sd_spi_status_t value) {
    sd_last_status = value;
}

static unsigned char sd_get_last_cmd_value(void) {
    return sd_last_cmd_value;
}

static void sd_set_last_cmd_value(unsigned char value) {
    sd_last_cmd_value = value;
}

static unsigned char sd_get_last_r1_value(void) {
    return sd_last_r1_value;
}

static void sd_set_last_r1_value(unsigned char value) {
    sd_last_r1_value = value;
}

static unsigned char sd_get_last_token_value(void) {
    return sd_last_token_value;
}

static void sd_set_last_token_value(unsigned char value) {
    sd_last_token_value = value;
}

static void sd_spi_clock_bytes(unsigned char count) {
    while (count-- != 0) {
        (void)platform_spi_transfer(0xFF);
    }
}

static void sd_spi_select(void) {
    platform_spi_set_cs(0);
    (void)platform_spi_transfer(0xFF);
}

static void sd_spi_deselect(void) {
    platform_spi_set_cs(1);
    (void)platform_spi_transfer(0xFF);
}

static unsigned char sd_spi_wait_r1(unsigned int attempts) {
    unsigned char r1;

    while (attempts-- != 0) {
        r1 = platform_spi_transfer(0xFF);
        if ((r1 & 0x80) == 0) {
            return r1;
        }
    }

    return 0xFF;
}

static unsigned char sd_spi_cmd(unsigned char cmd, unsigned long arg, unsigned char crc) {
    unsigned char r1;

    sd_set_last_cmd_value(cmd);
    platform_spi_transfer((unsigned char)(0x40 | cmd));
    platform_spi_transfer((unsigned char)(arg >> 24));
    platform_spi_transfer((unsigned char)(arg >> 16));
    platform_spi_transfer((unsigned char)(arg >> 8));
    platform_spi_transfer((unsigned char)arg);
    platform_spi_transfer((unsigned char)(crc | 0x01));

    r1 = sd_spi_wait_r1(4096);
    sd_set_last_r1_value(r1);
    return r1;
}

static sd_spi_status_t sd_spi_send_app_cmd(unsigned char acmd, unsigned long arg, unsigned char* out_r1) {
    unsigned char r1;

    r1 = sd_spi_cmd(55, 0, 0x01);
    if (r1 == 0xFF) {
        return SD_SPI_ERR_TIMEOUT;
    }

    r1 = sd_spi_cmd(acmd, arg, 0x01);
    if (r1 == 0xFF) {
        return SD_SPI_ERR_TIMEOUT;
    }

    *out_r1 = r1;
    return SD_SPI_OK;
}

void sd_spi_reset(void) {
    sd_set_initialized(0);
    sd_set_high_capacity(0);
    sd_set_last_status(SD_SPI_OK);
    sd_set_last_cmd_value(0xFF);
    sd_set_last_r1_value(0xFF);
    sd_set_last_token_value(0xFF);
}

sd_spi_status_t sd_spi_init(void) {
    unsigned char r1;
    unsigned char r7_0;
    unsigned char r7_1;
    unsigned char r7_2;
    unsigned char r7_3;
    unsigned char ocr3;
    unsigned int attempts;

    sd_spi_reset();
    if (platform_spi_has_card_detect() && platform_spi_card_detect() == 0) {
        sd_set_last_status(SD_SPI_ERR_NO_CARD);
        return sd_get_last_status();
    }

    platform_spi_set_cs(1);
    sd_spi_clock_bytes(12);

    sd_spi_select();
    r1 = sd_spi_cmd(0, 0, 0x95);
    sd_spi_deselect();
    if (r1 != SD_R1_IDLE) {
        sd_set_last_status((r1 == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_R1);
        return sd_get_last_status();
    }

    sd_spi_select();
    r1 = sd_spi_cmd(8, 0x000001AAUL, 0x87);
    if (r1 == 0xFF) {
        sd_spi_deselect();
        sd_set_last_status(SD_SPI_ERR_TIMEOUT);
        return sd_get_last_status();
    }

    r7_0 = platform_spi_transfer(0xFF);
    r7_1 = platform_spi_transfer(0xFF);
    r7_2 = platform_spi_transfer(0xFF);
    r7_3 = platform_spi_transfer(0xFF);
    sd_spi_deselect();

    if (r1 != SD_R1_IDLE && r1 != 0x05) {
        sd_set_last_status(SD_SPI_ERR_R1);
        return sd_get_last_status();
    }

    if (r1 == SD_R1_IDLE) {
        if (r7_2 != 0x01 || r7_3 != 0xAA) {
            sd_set_last_status(SD_SPI_ERR_R1);
            return sd_get_last_status();
        }

        attempts = 0;
        do {
            sd_spi_select();
            if (sd_spi_send_app_cmd(41, 0x40000000UL, &r1) != SD_SPI_OK) {
                sd_spi_deselect();
                sd_set_last_status(SD_SPI_ERR_TIMEOUT);
                return sd_get_last_status();
            }
            sd_spi_deselect();
            attempts++;
        } while (r1 != SD_R1_READY && attempts < 4096);

        if (r1 != SD_R1_READY) {
            sd_set_last_status(SD_SPI_ERR_TIMEOUT);
            return sd_get_last_status();
        }

        sd_spi_select();
        r1 = sd_spi_cmd(58, 0, 0x01);
        if (r1 == SD_R1_READY) {
            ocr3 = platform_spi_transfer(0xFF);
            (void)platform_spi_transfer(0xFF);
            (void)platform_spi_transfer(0xFF);
            (void)platform_spi_transfer(0xFF);
            sd_set_high_capacity((unsigned char)((ocr3 & 0x40) != 0));
        } else {
            (void)platform_spi_transfer(0xFF);
            (void)platform_spi_transfer(0xFF);
            (void)platform_spi_transfer(0xFF);
            (void)platform_spi_transfer(0xFF);
            sd_set_high_capacity(0);
        }
        sd_spi_deselect();
    } else {
        attempts = 0;
        do {
            sd_spi_select();
            if (sd_spi_send_app_cmd(41, 0, &r1) != SD_SPI_OK) {
                sd_spi_deselect();
                sd_set_last_status(SD_SPI_ERR_TIMEOUT);
                return sd_get_last_status();
            }
            sd_spi_deselect();
            attempts++;
        } while (r1 != SD_R1_READY && attempts < 4096);

        if (r1 != SD_R1_READY) {
            sd_set_last_status(SD_SPI_ERR_TIMEOUT);
            return sd_get_last_status();
        }
        sd_set_high_capacity(0);
    }

    if (!sd_get_high_capacity()) {
        sd_spi_select();
        r1 = sd_spi_cmd(16, 512UL, 0x01);
        sd_spi_deselect();
        if (r1 != SD_R1_READY) {
            sd_set_last_status((r1 == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_R1);
            return sd_get_last_status();
        }
    }

    sd_set_initialized(1);
    sd_set_last_status(SD_SPI_OK);
    return sd_get_last_status();
}

sd_spi_status_t sd_spi_read_block(unsigned int lba, unsigned char* buffer) {
    unsigned long arg;
    unsigned char r1;
    unsigned char token;
    unsigned int i;

    if (!sd_get_initialized()) {
        sd_set_last_status(SD_SPI_ERR_R1);
        return sd_get_last_status();
    }

    arg = (unsigned long)lba;
    if (!sd_get_high_capacity()) {
        arg <<= 9;
    }

    sd_spi_select();
    r1 = sd_spi_cmd(17, arg, 0x01);
    if (r1 != SD_R1_READY) {
        sd_set_last_token_value(0xFF);
        sd_spi_deselect();
        sd_set_last_status((r1 == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_R1);
        return sd_get_last_status();
    }

    token = 0xFF;
    for (i = 0; i < 4096; i++) {
        token = platform_spi_transfer(0xFF);
        if (token != 0xFF) {
            break;
        }
    }

    if (token != 0xFE) {
        sd_set_last_token_value(token);
        sd_spi_deselect();
        sd_set_last_status((token == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_TOKEN);
        return sd_get_last_status();
    }

    for (i = 0; i < 512; i++) {
        buffer[i] = platform_spi_transfer(0xFF);
    }

    (void)platform_spi_transfer(0xFF);
    (void)platform_spi_transfer(0xFF);
    sd_spi_deselect();

    sd_set_last_token_value(token);
    sd_set_last_status(SD_SPI_OK);
    return sd_get_last_status();
}

sd_spi_status_t sd_spi_last_status(void) {
    return sd_get_last_status();
}

unsigned char sd_spi_is_initialized(void) {
    return sd_get_initialized();
}

unsigned char sd_spi_is_high_capacity(void) {
    return sd_get_high_capacity();
}

unsigned char sd_spi_last_cmd(void) {
    return sd_get_last_cmd_value();
}

unsigned char sd_spi_last_r1(void) {
    return sd_get_last_r1_value();
}

unsigned char sd_spi_last_token(void) {
    return sd_get_last_token_value();
}
