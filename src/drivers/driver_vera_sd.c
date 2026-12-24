/* SD SPI/VERA implementation with behavioral comparison to Frank van den Hoef's
 * X16 fat32/sdcard.s (Copyright (C) 2020), explicitly retained at
 * fbe32a60704f555c0515fe8d3cb76857eb56d670 under its BSD-2-Clause component policy.
 * Upstream notice/policy: assets/licenses/X16-{BSD2.txt,LICENSE.md}.
 * Project C/platform adaptations use GPL-3.0-only and retain upstream terms.
 * The original consulted revision is not recovered; this is the current
 * documented reference, not an assertion of a verbatim import or firmware ID.
 * Complete review/scope: docs/audit/PROVENANCE_CLOSURE_20261224.md. */
#include "driver_vera_sd.h"
#include "driver_vera_sd_internal.h"

#define VERA_SPI_DATA_REG 0x1E
#define VERA_SPI_CTRL_REG 0x1F
#define VERA_SPI_CTRL_BUSY 0x80
/* Confirmed on installed R48.156.1 by the retained VERACOMP observation;
 * also the pinned rev4/R48 RTL mapping. See VERA_COMPATIBILITY.md. */
#define VERA_SPI_CTRL_AUTOTX 0x04
#define VERA_SPI_CTRL_SLOW 0x02
#define VERA_SPI_CTRL_SELECT 0x01

#if defined(_Z80)
unsigned char z80_vera_sd_read_data_block(unsigned char* buffer) __z88dk_fastcall;
#endif
#if defined(_6502)
unsigned char __fastcall__ mos6502_vera_sd_read_data_block(unsigned char* buffer);
#endif

static unsigned char vera_sd_wait_not_busy(vera_sd_driver_t* driver, unsigned int attempts) {
    while (attempts-- != 0) {
        if ((driver->read_reg(driver->context, VERA_SPI_CTRL_REG) & VERA_SPI_CTRL_BUSY) == 0) {
            return 1;
        }
    }

    return 0;
}

void vera_sd_deselect(vera_sd_driver_t* driver);

static void vera_sd_write_ctrl(vera_sd_driver_t* driver) {
    /* Avoid changing control bits while a transfer is still in progress. */
    if (!vera_sd_wait_not_busy(driver, 65535U)) {
        driver->last_status = SD_SPI_ERR_TIMEOUT;
        return;
    }
    driver->write_reg(driver->context,
                      VERA_SPI_CTRL_REG,
                      (unsigned char)(driver->ctrl_shadow &
                                      (VERA_SPI_CTRL_AUTOTX |
                                       VERA_SPI_CTRL_SLOW |
                                       VERA_SPI_CTRL_SELECT)));
}

static void vera_sd_set_select(vera_sd_driver_t* driver, unsigned char asserted) {
    driver->ctrl_shadow &= (unsigned char)~VERA_SPI_CTRL_SELECT;
    if (asserted != 0) {
        driver->ctrl_shadow |= VERA_SPI_CTRL_SELECT;
    }
    vera_sd_write_ctrl(driver);
}

static void vera_sd_set_slow(vera_sd_driver_t* driver, unsigned char slow) {
    driver->ctrl_shadow &= (unsigned char)~VERA_SPI_CTRL_SLOW;
    if (slow != 0) {
        driver->ctrl_shadow |= VERA_SPI_CTRL_SLOW;
    }
    vera_sd_write_ctrl(driver);
}

void vera_sd_set_autotx(vera_sd_driver_t* driver, unsigned char enable) {
    driver->ctrl_shadow &= (unsigned char)~VERA_SPI_CTRL_AUTOTX;
    if (enable != 0) {
        driver->ctrl_shadow |= VERA_SPI_CTRL_AUTOTX;
    }
    vera_sd_write_ctrl(driver);
}

unsigned char vera_sd_transfer(vera_sd_driver_t* driver, unsigned char tx_byte) {
    driver->write_reg(driver->context, VERA_SPI_DATA_REG, tx_byte);

    if (!vera_sd_wait_not_busy(driver, 65535U)) {
        driver->last_status = SD_SPI_ERR_TIMEOUT;
        return 0xFF;
    }

    return driver->read_reg(driver->context, VERA_SPI_DATA_REG);
}

static void vera_sd_clock_bytes(vera_sd_driver_t* driver, unsigned char count) {
    while (count-- != 0) {
        (void)vera_sd_transfer(driver, 0xFF);
    }
}

unsigned char vera_sd_wait_ready(vera_sd_driver_t* driver, unsigned int attempts) {
    unsigned char value;

    while (attempts-- != 0) {
        value = vera_sd_transfer(driver, 0xFF);
        if (value == 0xFF) {
            /* A timed-out controller also returns FF. It is not card-ready. */
            return (unsigned char)(driver->last_status != SD_SPI_ERR_TIMEOUT);
        }
    }

    driver->last_status = SD_SPI_ERR_TIMEOUT;
    return 0;
}

unsigned char vera_sd_select(vera_sd_driver_t* driver) {
    vera_sd_set_select(driver, 1);
    if (!vera_sd_wait_ready(driver, 4096)) {
        vera_sd_deselect(driver);
        return 0;
    }

    return 1;
}

void vera_sd_deselect(vera_sd_driver_t* driver) {
    vera_sd_set_select(driver, 0);
    (void)vera_sd_transfer(driver, 0xFF);
}

static unsigned char vera_sd_is_valid_r1(unsigned char r1) {
    /* Match X16 ROM: response byte is valid when bit 7 clears. */
    return (unsigned char)((r1 & 0x80) == 0);
}

static unsigned char vera_sd_wait_r1(vera_sd_driver_t* driver, unsigned int attempts) {
    unsigned char r1;

    while (attempts-- != 0) {
        r1 = vera_sd_transfer(driver, 0xFF);
        if (vera_sd_is_valid_r1(r1)) {
            return r1;
        }
    }

    return 0xFF;
}

unsigned char vera_sd_cmd(vera_sd_driver_t* driver,
                          unsigned char cmd,
                          unsigned long arg,
                          unsigned char crc) {
    unsigned char r1;

    driver->last_cmd = cmd;
    (void)vera_sd_transfer(driver, (unsigned char)(0x40 | cmd));
    (void)vera_sd_transfer(driver, (unsigned char)(arg >> 24));
    (void)vera_sd_transfer(driver, (unsigned char)(arg >> 16));
    (void)vera_sd_transfer(driver, (unsigned char)(arg >> 8));
    (void)vera_sd_transfer(driver, (unsigned char)arg);
    (void)vera_sd_transfer(driver, (unsigned char)(crc | 0x01));

    /* Local bound: eleven response samples. X16's comparison implementation
     * predecrements its (10 + 1) counter; that is not an identical retry loop. */
    r1 = vera_sd_wait_r1(driver, 11);
    driver->last_r1 = r1;
    return r1;
}

static sd_spi_status_t vera_sd_send_app_cmd(vera_sd_driver_t* driver,
                                            unsigned char acmd,
                                            unsigned long arg,
                                            unsigned char* out_r1) {
    unsigned char r1;

    r1 = vera_sd_cmd(driver, 55, 0, 0x01);
    if (r1 == 0xFF) {
        return SD_SPI_ERR_TIMEOUT;
    }

    r1 = vera_sd_cmd(driver, acmd, arg, 0x01);
    if (r1 == 0xFF) {
        return SD_SPI_ERR_TIMEOUT;
    }

    *out_r1 = r1;
    return SD_SPI_OK;
}

/* Both card generations use the same bounded ACMD41 handshake; only HCS differs. */
static unsigned char vera_sd_wait_init(vera_sd_driver_t* driver, unsigned long arg) {
    unsigned int attempts = 4096;
    unsigned char r1;
    do {
        if (!vera_sd_select(driver)) return 0;
        if (vera_sd_send_app_cmd(driver, 41, arg, &r1) != SD_SPI_OK)
            driver->last_status = SD_SPI_ERR_TIMEOUT;
        vera_sd_deselect(driver);
        if (driver->last_status == SD_SPI_ERR_TIMEOUT) return 0;
        if (r1 == 0) return 1;
    } while (--attempts);
    driver->last_status = SD_SPI_ERR_TIMEOUT;
    return 0;
}
void vera_sd_driver_init(vera_sd_driver_t* driver,
                         void* context,
                         void (*write_reg)(void* context, unsigned char reg, unsigned char value),
                         unsigned char (*read_reg)(void* context, unsigned char reg)) {
    driver->context = context;
    driver->write_reg = write_reg;
    driver->read_reg = read_reg;
    vera_sd_reset(driver);
}

void vera_sd_reset(vera_sd_driver_t* driver) {
    driver->initialized = 0;
    driver->high_capacity = 0;
    driver->last_status = SD_SPI_OK;
    driver->last_cmd = 0xFF;
    driver->last_r1 = 0xFF;
    driver->last_token = 0xFF;
    driver->ctrl_shadow = 0;

    /* Drain any pending transfer before clearing control state. */
    (void)vera_sd_wait_not_busy(driver, 65535U);
    vera_sd_write_ctrl(driver);
}

sd_spi_status_t vera_sd_init_card(vera_sd_driver_t* driver) {
    unsigned char r1;
    unsigned char r7_0;
    unsigned char r7_1;
    unsigned char r7_2;
    unsigned char r7_3;
    unsigned char ocr0;
    unsigned char ocr1;
    unsigned char ocr2;
    unsigned char ocr3;

    vera_sd_reset(driver);
    vera_sd_set_slow(driver, 1);
    vera_sd_set_select(driver, 0);
    vera_sd_clock_bytes(driver, 12);

    if (!vera_sd_select(driver)) {
        return driver->last_status;
    }
    r1 = vera_sd_cmd(driver, 0, 0, 0x95);
    vera_sd_deselect(driver);
    if (r1 != 0x01) {
        driver->last_status = (r1 == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_R1;
        return driver->last_status;
    }

    if (!vera_sd_select(driver)) {
        return driver->last_status;
    }
    r1 = vera_sd_cmd(driver, 8, 0x000001AAUL, 0x87);
    if (r1 == 0xFF) {
        vera_sd_deselect(driver);
        driver->last_status = SD_SPI_ERR_TIMEOUT;
        return driver->last_status;
    }

    r7_0 = vera_sd_transfer(driver, 0xFF);
    r7_1 = vera_sd_transfer(driver, 0xFF);
    r7_2 = vera_sd_transfer(driver, 0xFF);
    r7_3 = vera_sd_transfer(driver, 0xFF);
    vera_sd_deselect(driver);

    if (r1 != 0x01 && r1 != 0x05) {
        driver->last_status = SD_SPI_ERR_R1;
        return driver->last_status;
    }

    if (r1 == 0x01) {
        if (r7_0 == 0x00 && r7_1 == 0x00 && r7_2 == 0x00 && r7_3 == 0x00) {
            driver->last_status = SD_SPI_ERR_R1;
            return driver->last_status;
        }

        if (r7_2 != 0x01 || r7_3 != 0xAA) {
            driver->last_status = SD_SPI_ERR_R1;
            return driver->last_status;
        }

        if (!vera_sd_wait_init(driver, 0x40000000UL)) return driver->last_status;

        if (!vera_sd_select(driver)) {
            return driver->last_status;
        }
        r1 = vera_sd_cmd(driver, 58, 0, 0x01);
        if (r1 == 0x00) {
            ocr0 = vera_sd_transfer(driver, 0xFF);
            ocr1 = vera_sd_transfer(driver, 0xFF);
            ocr2 = vera_sd_transfer(driver, 0xFF);
            ocr3 = vera_sd_transfer(driver, 0xFF);

            if (ocr0 == 0x00 && ocr1 == 0x00 && ocr2 == 0x00 && ocr3 == 0x00) {
                vera_sd_deselect(driver);
                driver->last_status = SD_SPI_ERR_R1;
                return driver->last_status;
            }

            /* Match X16 ROM behavior: require CCS/block-addressing card in SDv2 path. */
            if ((ocr0 & 0x40) == 0) {
                vera_sd_deselect(driver);
                driver->last_status = SD_SPI_ERR_R1;
                return driver->last_status;
            }
            driver->high_capacity = 1;
        } else {
            (void)vera_sd_transfer(driver, 0xFF);
            (void)vera_sd_transfer(driver, 0xFF);
            (void)vera_sd_transfer(driver, 0xFF);
            (void)vera_sd_transfer(driver, 0xFF);
            vera_sd_deselect(driver);
            driver->last_status = (r1 == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_R1;
            return driver->last_status;
        }
        vera_sd_deselect(driver);
    } else {
        if (!vera_sd_wait_init(driver, 0)) return driver->last_status;
        driver->high_capacity = 0;
    }

#if !defined(JRE8BOS_STAGE0)
    /* Match X16: switch to full speed after successful init. */
    vera_sd_set_slow(driver, 0);
#endif
    driver->initialized = (unsigned char)(driver->last_status == SD_SPI_OK);
    return driver->last_status;
}

sd_spi_status_t vera_sd_read_block(vera_sd_driver_t* driver,
                                   unsigned int lba,
                                   unsigned char* buffer) {
    unsigned long arg;
    unsigned char r1;
    unsigned int i;
    unsigned char token;
#if !defined(_Z80) && !defined(_6502)
    unsigned char rx;
#endif

    if (!driver->initialized) {
        driver->last_status = SD_SPI_ERR_R1;
        return driver->last_status;
    }
    driver->last_token = 0xFF;
    /* Timeout is sticky through payload/CRC/deselect within one operation;
     * a retry starts a fresh status without letting cleanup erase a failure. */
    driver->last_status = SD_SPI_OK;

    /* Match X16 read path: explicit reads with AUTOTX disabled and one command attempt. */
    vera_sd_set_autotx(driver, 0);

    arg = (unsigned long)lba;
    if (!driver->high_capacity) {
        arg <<= 9;
    }

    if (!vera_sd_select(driver)) {
        return driver->last_status;
    }
    r1 = vera_sd_cmd(driver, 17, arg, 0x01);
    if (r1 != 0x00) {
        driver->last_token = 0xFF;
        vera_sd_deselect(driver);
        driver->last_status = (r1 == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_R1;
        return driver->last_status;
    }

    token = 0xFF;
    i = 0;
    do {
        token = vera_sd_transfer(driver, 0xFF);
        if (driver->last_status == SD_SPI_ERR_TIMEOUT) break;
        i++;
        if (token != 0xFF) {
            break;
        }
    } while (i != 0);
    driver->last_token = token;
    if (token != 0xFE) {
        vera_sd_deselect(driver);
        driver->last_status = (token == 0xFF) ? SD_SPI_ERR_TIMEOUT : SD_SPI_ERR_TOKEN;
        return driver->last_status;
    }

#if defined(_Z80)
    (void)i;
    if (!z80_vera_sd_read_data_block(buffer)) {
        vera_sd_deselect(driver);
        driver->last_status = SD_SPI_ERR_TIMEOUT;
        return driver->last_status;
    }
#elif defined(_6502)
    (void)i;
    if (!mos6502_vera_sd_read_data_block(buffer)) {
        vera_sd_deselect(driver);
        driver->last_status = SD_SPI_ERR_TIMEOUT;
        return driver->last_status;
    }
#else
    for (i = 0; i < 512; i++) {
        rx = vera_sd_transfer(driver, 0xFF);
        if (driver->last_status == SD_SPI_ERR_TIMEOUT) break;
        buffer[i] = rx;
    }
#endif

    (void)vera_sd_transfer(driver, 0xFF);
    (void)vera_sd_transfer(driver, 0xFF);
    vera_sd_deselect(driver);

    return driver->last_status;
}
