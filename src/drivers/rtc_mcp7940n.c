#include "rtc_mcp7940n.h"

#define MCP7940N_ADDRESS 0x6F
#define MCP7940N_REG_SECONDS 0x00
#define MCP7940N_ST 0x80
#define MCP7940N_HOUR_12 0x40
#define MCP7940N_HOUR_PM 0x20
#define MCP7940N_OSCRUN 0x20
#define MCP7940N_PWRFAIL 0x10
#define MCP7940N_VBATEN 0x08
#define MCP7940N_REG_CONTROL 0x07
#define MCP7940N_SQWEN 0x40
#define MCP7940N_SQWFS_MASK 0x03

static unsigned char rtc_from_bcd(unsigned char value) {
    return (unsigned char)(((value >> 4) * 10) + (value & 0x0F));
}

#ifndef RTC_READ_ONLY
static unsigned char rtc_to_bcd(unsigned char value) {
    return (unsigned char)(((value / 10) << 4) | (value % 10));
}

#endif
static unsigned char rtc_bcd_valid(unsigned char value, unsigned char maximum) {
    if ((value & 0x0F) > 9 || ((value >> 4) & 0x0F) > 9) {
        return 0;
    }
    return (unsigned char)(rtc_from_bcd(value) <= maximum);
}

static unsigned char rtc_is_leap_year(unsigned int year) {
    return (unsigned char)((year & 3U) == 0);
}

static unsigned char rtc_days_in_month(unsigned int year, unsigned char month) {
    static const unsigned char days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month == 2 && rtc_is_leap_year(year)) {
        return 29;
    }
    return days[month - 1];
}

static unsigned char rtc_weekday(unsigned int year, unsigned char month, unsigned char day) {
    static const unsigned char offsets[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    unsigned int y = year;

    if (month < 3) {
        y--;
    }
    return (unsigned char)(((y + y / 4 - y / 100 + y / 400 +
                              offsets[month - 1] + day) % 7) + 1);
}

static unsigned char rtc_decode_hour(unsigned char reg, unsigned char* hour) {
    unsigned char decoded;

    if ((reg & MCP7940N_HOUR_12) != 0) {
        if (!rtc_bcd_valid((unsigned char)(reg & 0x1F), 12)) {
            return 0;
        }
        decoded = rtc_from_bcd((unsigned char)(reg & 0x1F));
        if (decoded == 0) {
            return 0;
        }
        if (decoded == 12) {
            decoded = 0;
        }
        if ((reg & MCP7940N_HOUR_PM) != 0) {
            decoded = (unsigned char)(decoded + 12);
        }
    } else {
        if (!rtc_bcd_valid((unsigned char)(reg & 0x3F), 23)) {
            return 0;
        }
        decoded = rtc_from_bcd((unsigned char)(reg & 0x3F));
    }
    *hour = decoded;
    return 1;
}

static rtc_status_t rtc_status_from_i2c(i2c_status_t status) {
    return status == I2C_ERR_NACK ? RTC_ERR_NOT_FOUND : RTC_ERR_IO;
}

static rtc_status_t rtc_stop_with_status(i2c_bus_t* bus,
                                         i2c_status_t status,
                                         unsigned char nack_not_found) {
    (void)i2c_stop(bus);
    if (status == I2C_ERR_NACK && !nack_not_found) {
        return RTC_ERR_IO;
    }
    return rtc_status_from_i2c(status);
}

static rtc_status_t rtc_read_registers(i2c_bus_t* bus,
                                       unsigned char first,
                                       unsigned char* values,
                                       unsigned char count) {
    unsigned char i;
    i2c_status_t status;

    status = i2c_start(bus);
    if (status != I2C_OK) {
        return rtc_status_from_i2c(status);
    }
    status = i2c_write_byte(bus, (unsigned char)(MCP7940N_ADDRESS << 1));
    if (status != I2C_OK) {
        return rtc_stop_with_status(bus, status, 1);
    }
    status = i2c_write_byte(bus, first);
    if (status != I2C_OK) {
        return rtc_stop_with_status(bus, status, 0);
    }
    status = i2c_restart(bus);
    if (status != I2C_OK) {
        return rtc_stop_with_status(bus, status, 0);
    }
    status = i2c_write_byte(bus, (unsigned char)((MCP7940N_ADDRESS << 1) | 1));
    if (status != I2C_OK) {
        return rtc_stop_with_status(bus, status, 1);
    }
    for (i = 0; i < count; i++) {
        status = i2c_read_byte(bus, &values[i], (unsigned char)(i + 1 < count));
        if (status != I2C_OK) {
            return rtc_stop_with_status(bus, status, 0);
        }
    }
    status = i2c_stop(bus);
    return status == I2C_OK ? RTC_OK : RTC_ERR_IO;
}

#ifndef RTC_READ_ONLY
static rtc_status_t rtc_write_registers(i2c_bus_t* bus,
                                        unsigned char first,
                                        const unsigned char* values,
                                        unsigned char count) {
    unsigned char i;
    i2c_status_t status;

    status = i2c_start(bus);
    if (status != I2C_OK) {
        return rtc_status_from_i2c(status);
    }
    status = i2c_write_byte(bus, (unsigned char)(MCP7940N_ADDRESS << 1));
    if (status != I2C_OK) {
        return rtc_stop_with_status(bus, status, 1);
    }
    status = i2c_write_byte(bus, first);
    if (status != I2C_OK) {
        return rtc_stop_with_status(bus, status, 0);
    }
    for (i = 0; i < count; i++) {
        status = i2c_write_byte(bus, values[i]);
        if (status != I2C_OK) {
            return rtc_stop_with_status(bus, status, 0);
        }
    }
    status = i2c_stop(bus);
    return status == I2C_OK ? RTC_OK : RTC_ERR_IO;
}

#endif
rtc_status_t rtc_mcp7940n_probe(i2c_bus_t* bus) {
    i2c_status_t status = i2c_start(bus);

    if (status != I2C_OK) {
        return rtc_status_from_i2c(status);
    }
    status = i2c_write_byte(bus, (unsigned char)(MCP7940N_ADDRESS << 1));
    (void)i2c_stop(bus);
    return status == I2C_OK ? RTC_OK : rtc_status_from_i2c(status);
}

rtc_status_t rtc_mcp7940n_read(i2c_bus_t* bus, rtc_datetime_t* value) {
    unsigned char registers[7];
    unsigned char hour;
    rtc_status_t status = rtc_read_registers(bus, MCP7940N_REG_SECONDS, registers, 7);

    if (status != RTC_OK) {
        return status;
    }
    if ((registers[0] & MCP7940N_ST) == 0 ||
        (registers[3] & MCP7940N_VBATEN) == 0) {
        return RTC_ERR_NOT_SET;
    }
    if ((registers[3] & MCP7940N_OSCRUN) == 0) {
        return RTC_ERR_OSCILLATOR;
    }
    if (!rtc_bcd_valid((unsigned char)(registers[0] & 0x7F), 59) ||
        !rtc_bcd_valid((unsigned char)(registers[1] & 0x7F), 59) ||
        !rtc_bcd_valid((unsigned char)(registers[4] & 0x3F), 31) ||
        !rtc_bcd_valid((unsigned char)(registers[5] & 0x1F), 12) ||
        !rtc_bcd_valid(registers[6], 99)) {
        return RTC_ERR_INVALID;
    }

    if (!rtc_decode_hour(registers[2], &hour)) {
        return RTC_ERR_INVALID;
    }

    value->year = (unsigned int)(2000 + rtc_from_bcd(registers[6]));
    value->month = rtc_from_bcd((unsigned char)(registers[5] & 0x1F));
    value->day = rtc_from_bcd((unsigned char)(registers[4] & 0x3F));
    if (value->month == 0 || value->day == 0 ||
        value->day > rtc_days_in_month(value->year, value->month)) {
        return RTC_ERR_INVALID;
    }
    value->weekday = rtc_weekday(value->year, value->month, value->day);
    value->hour = hour;
    value->minute = rtc_from_bcd((unsigned char)(registers[1] & 0x7F));
    value->second = rtc_from_bcd((unsigned char)(registers[0] & 0x7F));
    value->power_failed = (unsigned char)((registers[3] & MCP7940N_PWRFAIL) != 0);
    return RTC_OK;
}

#ifndef RTC_READ_ONLY
rtc_status_t rtc_mcp7940n_set_date(i2c_bus_t* bus,
                                   unsigned int year,
                                   unsigned char month,
                                   unsigned char day) {
    unsigned char registers[7];
    unsigned char oscillator_wait;
    unsigned char start_retry;
    unsigned char seconds_register;
    unsigned char second = 0;
    unsigned char minute = 0;
    unsigned char hour = 0;
    rtc_status_t status;

    if (year < 2000 || year > 2099 || month < 1 || month > 12 || day < 1 ||
        day > rtc_days_in_month(year, month)) {
        return RTC_ERR_INVALID;
    }

    status = rtc_read_registers(bus, MCP7940N_REG_SECONDS, registers, 7);
    if (status != RTC_OK) {
        return status;
    }
    if (rtc_bcd_valid((unsigned char)(registers[0] & 0x7F), 59) &&
        rtc_bcd_valid((unsigned char)(registers[1] & 0x7F), 59)) {
        second = rtc_from_bcd((unsigned char)(registers[0] & 0x7F));
        minute = rtc_from_bcd((unsigned char)(registers[1] & 0x7F));
        (void)rtc_decode_hour(registers[2], &hour);
    }

    seconds_register = rtc_to_bcd(second);
    if ((registers[0] & MCP7940N_ST) != 0) {
        status = rtc_write_registers(bus, MCP7940N_REG_SECONDS, &seconds_register, 1);
        if (status != RTC_OK) {
            return status;
        }
        for (oscillator_wait = 0; oscillator_wait < 64; oscillator_wait++) {
            status = rtc_read_registers(bus, 0x03, &registers[3], 1);
            if (status != RTC_OK) {
                return status;
            }
            if ((registers[3] & MCP7940N_OSCRUN) == 0) {
                break;
            }
        }
        if ((registers[3] & MCP7940N_OSCRUN) != 0) {
            return RTC_ERR_IO;
        }
    }

    registers[0] = seconds_register;
    registers[1] = rtc_to_bcd(minute);
    registers[2] = rtc_to_bcd(hour);
    registers[3] = (unsigned char)(MCP7940N_VBATEN |
                                   rtc_weekday(year, month, day));
    registers[4] = rtc_to_bcd(day);
    registers[5] = rtc_to_bcd(month);
    registers[6] = rtc_to_bcd((unsigned char)(year - 2000));
    status = rtc_write_registers(bus, MCP7940N_REG_SECONDS, registers, 7);
    if (status != RTC_OK) {
        return status;
    }
    for (start_retry = 0; start_retry < 4; start_retry++) {
        seconds_register = (unsigned char)(rtc_to_bcd(second) | MCP7940N_ST);
        status = rtc_write_registers(bus, MCP7940N_REG_SECONDS,
                                     &seconds_register, 1);
        if (status != RTC_OK) {
            return status;
        }
        status = rtc_read_registers(bus, MCP7940N_REG_SECONDS,
                                    &registers[0], 1);
        if (status != RTC_OK) {
            return status;
        }
        if ((registers[0] & MCP7940N_ST) != 0) {
            break;
        }
    }
    if ((registers[0] & MCP7940N_ST) == 0) {
        return RTC_ERR_IO;
    }
    for (oscillator_wait = 0; oscillator_wait < 64; oscillator_wait++) {
        status = rtc_read_registers(bus, 0x03, &registers[3], 1);
        if (status != RTC_OK) {
            return status;
        }
        if ((registers[3] & MCP7940N_OSCRUN) != 0) {
            return RTC_OK;
        }
    }
    return RTC_ERR_OSCILLATOR;
}

rtc_status_t rtc_mcp7940n_set_time(i2c_bus_t* bus,
                                   unsigned char hour,
                                   unsigned char minute,
                                   unsigned char second) {
    unsigned char registers[4];
    unsigned char oscillator_wait;
    unsigned char start_retry;
    rtc_status_t status;

    if (hour > 23 || minute > 59 || second > 59) {
        return RTC_ERR_INVALID;
    }
    status = rtc_read_registers(bus, MCP7940N_REG_SECONDS, registers, 4);
    if (status != RTC_OK) {
        return status;
    }
    if ((registers[3] & MCP7940N_VBATEN) == 0) {
        return RTC_ERR_NOT_SET;
    }

    if ((registers[0] & MCP7940N_ST) != 0) {
        registers[0] = (unsigned char)(registers[0] & 0x7F);
        status = rtc_write_registers(bus, MCP7940N_REG_SECONDS, registers, 1);
        if (status != RTC_OK) {
            return status;
        }
        for (oscillator_wait = 0; oscillator_wait < 64; oscillator_wait++) {
            status = rtc_read_registers(bus, 0x03, &registers[3], 1);
            if (status != RTC_OK) {
                return status;
            }
            if ((registers[3] & MCP7940N_OSCRUN) == 0) {
                break;
            }
        }
        if ((registers[3] & MCP7940N_OSCRUN) != 0) {
            return RTC_ERR_IO;
        }
    }

    registers[0] = rtc_to_bcd(second);
    registers[1] = rtc_to_bcd(minute);
    registers[2] = rtc_to_bcd(hour);
    status = rtc_write_registers(bus, MCP7940N_REG_SECONDS, registers, 3);
    if (status != RTC_OK) {
        return status;
    }

    for (start_retry = 0; start_retry < 4; start_retry++) {
        registers[0] = (unsigned char)(rtc_to_bcd(second) | MCP7940N_ST);
        status = rtc_write_registers(bus, MCP7940N_REG_SECONDS, registers, 1);
        if (status != RTC_OK) {
            return status;
        }
        status = rtc_read_registers(bus, MCP7940N_REG_SECONDS, registers, 1);
        if (status != RTC_OK) {
            return status;
        }
        if ((registers[0] & MCP7940N_ST) != 0) {
            break;
        }
    }
    if ((registers[0] & MCP7940N_ST) == 0) {
        return RTC_ERR_IO;
    }
    for (oscillator_wait = 0; oscillator_wait < 64; oscillator_wait++) {
        status = rtc_read_registers(bus, 0x03, &registers[3], 1);
        if (status != RTC_OK) {
            return status;
        }
        if ((registers[3] & MCP7940N_OSCRUN) != 0) {
            return RTC_OK;
        }
    }
    return RTC_ERR_OSCILLATOR;
}

rtc_status_t rtc_mcp7940n_set_square_wave(i2c_bus_t* bus, unsigned int frequency) {
    unsigned char control;
    unsigned char expected;
    unsigned char frequency_bits;
    rtc_status_t status;

    if (frequency == 0) {
        frequency_bits = 0;
    } else if (frequency == 1) {
        frequency_bits = 0;
    } else if (frequency == 4096) {
        frequency_bits = 1;
    } else if (frequency == 8192) {
        frequency_bits = 2;
    } else if (frequency == 32768U) {
        frequency_bits = 3;
    } else {
        return RTC_ERR_INVALID;
    }

    status = rtc_read_registers(bus, MCP7940N_REG_CONTROL, &control, 1);
    if (status != RTC_OK) {
        return status;
    }
    control &= (unsigned char)~(MCP7940N_SQWEN | MCP7940N_SQWFS_MASK);
    if (frequency != 0) {
        control |= (unsigned char)(MCP7940N_SQWEN | frequency_bits);
    }
    expected = control;
    status = rtc_write_registers(bus, MCP7940N_REG_CONTROL, &control, 1);
    if (status != RTC_OK) {
        return status;
    }
    status = rtc_read_registers(bus, MCP7940N_REG_CONTROL, &control, 1);
    if (status != RTC_OK) {
        return status;
    }
    return control == expected ? RTC_OK : RTC_ERR_IO;
}

rtc_status_t rtc_mcp7940n_read_status(i2c_bus_t* bus, rtc_mcp7940n_status_t* value) {
    rtc_status_t status;

    status = rtc_read_registers(bus, MCP7940N_REG_SECONDS, &value->seconds, 1);
    if (status != RTC_OK) {
        return status;
    }
    status = rtc_read_registers(bus, 0x03, &value->weekday, 1);
    if (status != RTC_OK) {
        return status;
    }
    return rtc_read_registers(bus, MCP7940N_REG_CONTROL, &value->control, 1);
}
#endif
