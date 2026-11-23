#ifndef JRE8EMU_BOARD_H
#define JRE8EMU_BOARD_H

#include "bus.h"

typedef enum { EMU_6502, EMU_Z80 } emu_board_id;
typedef enum {
    EMU_TARGET_RAM, EMU_TARGET_ROM, EMU_TARGET_MMU,
    EMU_TARGET_UART, EMU_TARGET_GPIO, EMU_TARGET_VERA, EMU_TARGET_NONE
} emu_target;
typedef struct {
    emu_board_id id;
    const char *name;
    const char *cpu;
    const char *decoder_source;
    const char *mmu_source;
} emu_board;

const emu_board *emu_board_find(const char *name);
emu_target emu_board_decode(const emu_board *board, bool rom_disabled,
                            emu_space space, uint16_t address,
                            emu_direction direction);

#endif
