#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

emu_result emu_rom_load(emu_machine *machine, const char *path)
{
    uint8_t *data;
    size_t size;
    int extra, closed;
    bool failed;
    FILE *file = fopen(path, "rb");
    if (!file) return EMU_IO_ERROR;
    data = malloc(EMU_ROM_SIZE);
    if (!data) { fclose(file); return EMU_INVALID; }
    size = fread(data, 1, EMU_ROM_SIZE, file);
    extra = fgetc(file);
    failed = ferror(file) != 0;
    closed = fclose(file);
    if (failed || closed != 0) { free(data); return EMU_IO_ERROR; }
    if (size != EMU_ROM_SIZE || extra != EOF) { free(data); return EMU_INVALID; }
    memcpy(machine->rom, data, EMU_ROM_SIZE);
    free(data);
    return EMU_OK;
}
