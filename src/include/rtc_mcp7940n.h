#ifndef RTC_MCP7940N_H
#define RTC_MCP7940N_H

#include "i2c.h"

typedef enum {
    RTC_OK = 0,
    RTC_ERR_NOT_FOUND,
    RTC_ERR_IO,
    RTC_ERR_NOT_SET,
    RTC_ERR_OSCILLATOR,
    RTC_ERR_INVALID
} rtc_status_t;

typedef struct {
    unsigned int year;
    unsigned char month;
    unsigned char day;
    unsigned char weekday;
    unsigned char hour;
    unsigned char minute;
    unsigned char second;
    unsigned char power_failed;
} rtc_datetime_t;

typedef struct {
    unsigned char seconds;
    unsigned char weekday;
    unsigned char control;
} rtc_mcp7940n_status_t;

rtc_status_t rtc_mcp7940n_probe(i2c_bus_t* bus);
rtc_status_t rtc_mcp7940n_read(i2c_bus_t* bus, rtc_datetime_t* value);
rtc_status_t rtc_mcp7940n_set_date(i2c_bus_t* bus,
                                   unsigned int year,
                                   unsigned char month,
                                   unsigned char day);
rtc_status_t rtc_mcp7940n_set_time(i2c_bus_t* bus,
                                   unsigned char hour,
                                   unsigned char minute,
                                   unsigned char second);
rtc_status_t rtc_mcp7940n_set_square_wave(i2c_bus_t* bus, unsigned int frequency);
rtc_status_t rtc_mcp7940n_read_status(i2c_bus_t* bus, rtc_mcp7940n_status_t* value);

#endif
