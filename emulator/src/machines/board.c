#include "jre8emu/board.h"
#include <string.h>

static const emu_board boards[] = {
    { EMU_6502, "6502", "W65C02S",
      "src/firmware/IO/6502/6502Decoder.PLD (revision 02)",
      "src/firmware/MMU/Common/JRE8MMU.PLD (revision 10)" },
    { EMU_Z80, "z80", "Z80 (10 MHz board; exact part unconfirmed)",
      "src/firmware/IO/Z80/Z80Decoder.PLD (revision 05)",
      "src/firmware/MMU/Common/JRE8MMU.PLD (revision 10)" }
};

const emu_board *emu_board_find(const char *name)
{
    unsigned i;
    for (i = 0; i < sizeof boards / sizeof boards[0]; ++i)
        if (strcmp(name, boards[i].name) == 0) return &boards[i];
    return NULL;
}

emu_target emu_board_decode(const emu_board *board, bool rom_disabled,
                            emu_space space, uint16_t address,
                            emu_direction direction)
{
    bool io;
    unsigned slot;
    if (board->id == EMU_6502) {
        if (space != EMU_MEMORY) return EMU_TARGET_NONE;
        io = (address & 0xff00u) == 0xfe00u;
    } else {
        io = space == EMU_IO;
    }
    if (io) {
        /* Z80 GAL ignores upper address bits for these chip selects. */
        slot = (address & 0xffu) >> 5;
        switch (slot) {
        case 0:
            return direction == EMU_WRITE ? EMU_TARGET_MMU : EMU_TARGET_NONE;
        case 1: return EMU_TARGET_UART;
        case 2: return EMU_TARGET_GPIO;
        case 3: return EMU_TARGET_VERA;
        default: return EMU_TARGET_NONE;
        }
    }
    if (!rom_disabled) {
        if ((board->id == EMU_6502 && address >= 0x8000u) ||
            (board->id == EMU_Z80 && address < 0x8000u))
            return EMU_TARGET_ROM;
    }
    return EMU_TARGET_RAM;
}
