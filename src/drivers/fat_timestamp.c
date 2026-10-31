#include "fat_timestamp.h"
#include "platform_rtc_timestamp.h"

#define FAT_FALLBACK_DATE 0x0021U
#define MCP7940N_ST       0x80
#define MCP7940N_HOUR12   0x40
#define MCP7940N_PM       0x20
#define MCP7940N_OSCRUN   0x20
#define MCP7940N_VBATEN   0x08

static unsigned char fat_bcd_value(unsigned char value) {
    return (unsigned char)(((value >> 4) * 10U) + (value & 0x0FU));
}

static unsigned char fat_bcd_valid(unsigned char value, unsigned char maximum) {
    return (unsigned char)((value & 0x0FU) <= 9U &&
                           ((value >> 4) & 0x0FU) <= 9U &&
                           fat_bcd_value(value) <= maximum);
}

static unsigned char fat_days_in_month(unsigned int year, unsigned char month) {
    static const unsigned char days[] = { 31, 28, 31, 30, 31, 30,
                                          31, 31, 30, 31, 30, 31 };
    unsigned char result = days[month - 1];
    if (month == 2 && (year & 3U) == 0) result = 29;
    return result;
}

void fat_timestamp_get(fat_timestamp_t* value) {
    static unsigned char cached;
    static fat_timestamp_t current;
    unsigned char registers[7];
    unsigned char hour;
    unsigned char month;
    unsigned char day;
    unsigned char second;
    unsigned int year;

    if (cached) {
        *value = current;
        return;
    }
    current.date = FAT_FALLBACK_DATE;
    current.time = 0;
    *value = current;
    cached = 1;
    if (!platform_rtc_read_time_registers(registers) ||
        (registers[0] & MCP7940N_ST) == 0 ||
        (registers[3] & (MCP7940N_OSCRUN | MCP7940N_VBATEN)) !=
            (MCP7940N_OSCRUN | MCP7940N_VBATEN) ||
        !fat_bcd_valid((unsigned char)(registers[0] & 0x7FU), 59) ||
        !fat_bcd_valid((unsigned char)(registers[1] & 0x7FU), 59) ||
        !fat_bcd_valid((unsigned char)(registers[4] & 0x3FU), 31) ||
        !fat_bcd_valid((unsigned char)(registers[5] & 0x1FU), 12) ||
        !fat_bcd_valid(registers[6], 99)) return;

    year = (unsigned int)(2000U + fat_bcd_value(registers[6]));
    month = fat_bcd_value((unsigned char)(registers[5] & 0x1FU));
    day = fat_bcd_value((unsigned char)(registers[4] & 0x3FU));
    second = fat_bcd_value((unsigned char)(registers[0] & 0x7FU));
    if ((registers[2] & MCP7940N_HOUR12) != 0) {
        if (!fat_bcd_valid((unsigned char)(registers[2] & 0x1FU), 12)) return;
        hour = fat_bcd_value((unsigned char)(registers[2] & 0x1FU));
        if (hour == 0) return;
        if (hour == 12) hour = 0;
        if ((registers[2] & MCP7940N_PM) != 0) hour += 12;
    } else {
        if (!fat_bcd_valid((unsigned char)(registers[2] & 0x3FU), 23)) return;
        hour = fat_bcd_value((unsigned char)(registers[2] & 0x3FU));
    }
    if (month == 0 || day == 0 || day > fat_days_in_month(year, month)) return;

    value->date = (unsigned int)(((year - 1980U) << 9) |
                                 ((unsigned int)month << 5) | day);
    value->time = (unsigned int)(((unsigned int)hour << 11) |
                                 ((unsigned int)fat_bcd_value(
                                     (unsigned char)(registers[1] & 0x7FU)) << 5) |
                                 (second >> 1));
    current = *value;
}
