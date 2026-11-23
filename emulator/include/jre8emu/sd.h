#ifndef JRE8EMU_SD_H
#define JRE8EMU_SD_H

#include "bus.h"
#include <stdio.h>
typedef struct emu_sd_overlay emu_sd_overlay;
typedef struct {
    FILE *image;
    uint32_t sectors;
    bool selected, idle, app, crc_enabled, initialized;
    uint8_t command[6], command_count;
    uint8_t response[520];
    unsigned response_at, response_count, startup_clocks;
    uint8_t write_data[514];
    unsigned write_count;
    bool write_pending, multi_write;
    uint32_t write_lba;
    emu_tick busy_until;
    emu_sd_overlay *overlay;
    uint64_t commands, reads, writes;
    bool io_error;
} emu_sd;

void emu_sd_init(emu_sd *card);
emu_result emu_sd_open(emu_sd *card, const char *path);
void emu_sd_close(emu_sd *card);
void emu_sd_select(emu_sd *card, bool selected);
uint8_t emu_sd_transfer(emu_sd *card, uint8_t data, emu_tick tick);
emu_result emu_sd_sector_read(emu_sd *card, uint32_t lba, uint8_t *data);
emu_result emu_sd_sector_write(emu_sd *card, uint32_t lba, const uint8_t *data);

#endif
