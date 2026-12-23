#include "jre8emu/machine.h"
#include <stdio.h>
#include <stdlib.h>

/* Explicit checks remain active in release builds. Expected translations below
 * come from the GAL/MMU equations, not a second copy of the implementation. */
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
    exit(1); } } while (0)

static void write_byte(emu_machine *m, emu_space space, uint16_t addr, uint8_t data)
{
    emu_bus_access access = { m->now + 1, addr, space, EMU_WRITE, data };
    CHECK(emu_machine_access(m, &access) == EMU_OK);
}

static uint8_t read_byte(emu_machine *m, uint16_t addr)
{
    emu_bus_access access = { m->now + 1, addr, EMU_MEMORY, EMU_READ, 0 };
    CHECK(emu_machine_access(m, &access) == EMU_OK);
    return access.data;
}

static void test_board(const char *name)
{
    const emu_board *board = emu_board_find(name);
    emu_machine *m = malloc(sizeof *m);
    emu_space ctl_space = board->id == EMU_6502 ? EMU_MEMORY : EMU_IO;
    uint16_t ctl_addr = board->id == EMU_6502 ? 0xfe00 : 0x0000;
    uint16_t rom_addr = board->id == EMU_6502 ? 0x8000 : 0x0000;
    uint8_t peek;
    unsigned bank;
    emu_tick before;
    emu_bus_access access;
    CHECK(m != NULL);
    emu_machine_init(m, board);
    m->rom[0] = 0xa5;
    CHECK(read_byte(m, rom_addr) == 0xa5);
    write_byte(m, EMU_MEMORY, rom_addr, 0x12);
    CHECK(read_byte(m, rom_addr) == 0xa5);
    CHECK(m->ram[rom_addr] == 0); /* No write through the reset overlay. */

    write_byte(m, ctl_space, ctl_addr, 1); /* Reclaim ROM. */
    CHECK(read_byte(m, rom_addr) == 0);
    /* All 32 banks retain distinct content, including top physical address. */
    for (bank = 0; bank < 32; ++bank) {
        write_byte(m, ctl_space, ctl_addr, (uint8_t)(0x41u | (bank << 1)));
        write_byte(m, EMU_MEMORY, 0x4000, (uint8_t)bank);
        write_byte(m, EMU_MEMORY, 0x7fff, (uint8_t)(bank + 0x80));
    }
    CHECK(m->ram[0x7ffff] == 0x9f);
    for (bank = 0; bank < 32; ++bank) {
        write_byte(m, ctl_space, ctl_addr, (uint8_t)(0x40u | (bank << 1)));
        CHECK(m->mmu.rom_disabled); /* D0=0 cannot restore ROM. */
        CHECK(read_byte(m, 0x4000) == bank);
        CHECK(read_byte(m, 0x7fff) == bank + 0x80);
    }
    /* Bank 0 aliases low fixed RAM; bank 2 aliases $8000-$BFFF. */
    write_byte(m, ctl_space, ctl_addr, 0x40);
    write_byte(m, EMU_MEMORY, 0x4010, 0xab);
    CHECK(read_byte(m, 0x0010) == 0xab);
    write_byte(m, ctl_space, ctl_addr, 0x44);
    write_byte(m, EMU_MEMORY, 0x4020, 0xcd);
    CHECK(read_byte(m, 0x8020) == 0xcd);
    write_byte(m, EMU_MEMORY, 0x3fff, 0x33);
    write_byte(m, EMU_MEMORY, 0x8000, 0x88);
    write_byte(m, ctl_space, ctl_addr, 0x7e);
    CHECK(read_byte(m, 0x3fff) == 0x33);
    CHECK(read_byte(m, 0x8000) == 0x88);
    write_byte(m, ctl_space, ctl_addr, 0); /* Flat mapping. */
    CHECK(emu_mmu_ram_address(&m->mmu, 0x4000) == 0x4000);

    before = m->now;
    CHECK(emu_machine_peek(m, EMU_MEMORY, 0x0010, &peek) == EMU_OK);
    CHECK(peek == 0xab && m->now == before);
    access = (emu_bus_access){ before - 1, 0, EMU_MEMORY, EMU_WRITE, 0 };
    CHECK(emu_machine_access(m, &access) == EMU_BAD_TIME);
    CHECK(m->now == before);
    access = (emu_bus_access){ before, 0x10000, EMU_MEMORY, EMU_READ, 0 };
    CHECK(emu_machine_access(m, &access) == EMU_UNMAPPED);

    emu_machine_reset(m);
    CHECK(!m->mmu.rom_disabled && !m->mmu.bank_enabled && m->mmu.bank == 0);
    CHECK(m->ram[0x0010] == 0xab && m->now == before);
    CHECK(read_byte(m, rom_addr) == 0xa5);
    if (board->id == EMU_Z80) {
        /* Enabling the MMU window cannot override CPU-local ROM decode. */
        write_byte(m, EMU_IO, 0xab1f, 0x7e);
        CHECK(m->mmu.bank_enabled && m->mmu.bank == 31);
        CHECK(read_byte(m, 0x4000) == 0xff);
        CHECK(emu_board_decode(board, false, EMU_IO, 0xab60, EMU_READ)
              == EMU_TARGET_VERA);
    } else {
        CHECK(emu_board_decode(board, true, EMU_MEMORY, 0xfe80, EMU_READ)
              == EMU_TARGET_NONE);
        CHECK(emu_board_decode(board, false, EMU_MEMORY, 0xffff, EMU_READ)
              == EMU_TARGET_ROM);
        CHECK(emu_board_decode(board, true, EMU_MEMORY, 0xffff, EMU_READ)
              == EMU_TARGET_RAM);
    }
    access = (emu_bus_access){ m->now, board->id == EMU_6502 ? 0xfe7du : 0x7du,
                              ctl_space, EMU_READ, 0x55 };
    CHECK(emu_machine_access(m, &access) == EMU_OK && access.data==0);
    CHECK(access.data == 0); /* Rev4 top.v audio FIFO readback. */
    free(m);
}

int main(void)
{
    CHECK(emu_board_find("invalid") == NULL);
    test_board("6502");
    test_board("z80");
    puts("PASS: 65C02/Z80 decode, 32 banks, aliases, overlays, reset, inspection, time guards");
    return 0;
}
