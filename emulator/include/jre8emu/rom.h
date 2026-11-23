#ifndef JRE8EMU_ROM_H
#define JRE8EMU_ROM_H

#include "machine.h"
/* Requires exactly 32768 bytes. Failed loads preserve the previous ROM. */
emu_result emu_rom_load(emu_machine *machine, const char *path);

#endif
