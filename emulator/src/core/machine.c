#include "jre8emu/machine.h"
#include <string.h>

void emu_machine_init(emu_machine *machine, const emu_board *board)
{
    memset(machine, 0, sizeof *machine);
    memset(machine->rom, 0xff, sizeof machine->rom);
    machine->board = board;
    emu_mmu_reset(&machine->mmu);
    /* Configurable simulation default; installed oscillator is not confirmed. */
    emu_uart_init(&machine->uart, 1843200);
    emu_vera_init(&machine->vera);
    emu_gpio_init(&machine->gpio);
}

void emu_machine_reset(emu_machine *machine)
{
    emu_mmu_reset(&machine->mmu);
    emu_uart_reset(&machine->uart);
    emu_vera_reset(&machine->vera);
    emu_gpio_reset(&machine->gpio);
}

void emu_machine_destroy(emu_machine *machine) { emu_sd_close(&machine->vera.card); }

emu_result emu_machine_advance(emu_machine *machine, emu_tick until)
{
    emu_result result;
    if (until < machine->now) return EMU_BAD_TIME;
    result = emu_uart_advance(&machine->uart, until);
    if (result == EMU_OK) result = emu_vera_advance(&machine->vera, until);
    if (result == EMU_OK) result=emu_gpio_advance(&machine->gpio, until);
    if (result == EMU_OK) machine->now = until;
    return result;
}

emu_result emu_machine_access(emu_machine *machine, emu_bus_access *access)
{
    emu_target target;
    uint16_t address;
    emu_result result;
    if (access->tick < machine->now) return EMU_BAD_TIME;
    if (access->address > UINT16_MAX) return EMU_UNMAPPED;
    result = emu_machine_advance(machine, access->tick);
    if (result != EMU_OK) return result;
    address = (uint16_t)access->address;
    target = emu_board_decode(machine->board, machine->mmu.rom_disabled,
                              access->space, address, access->direction);
    switch (target) {
    case EMU_TARGET_RAM: {
        uint32_t physical = emu_mmu_ram_address(&machine->mmu, address);
        if (access->direction == EMU_WRITE) machine->ram[physical] = access->data;
        else access->data = machine->ram[physical];
        return EMU_OK;
    }
    case EMU_TARGET_ROM:
        if (access->direction == EMU_READ)
            access->data = machine->rom[address & 0x7fffu];
        return EMU_OK; /* Writes do not mutate ROM or hidden SRAM. */
    case EMU_TARGET_MMU:
        emu_mmu_write(&machine->mmu, access->data);
        return EMU_OK;
    case EMU_TARGET_UART:
        if (access->direction == EMU_WRITE)
            return emu_uart_write(&machine->uart, (uint8_t)(address & 7u), access->data);
        access->data = emu_uart_read(&machine->uart, (uint8_t)(address & 7u));
        return EMU_OK;
    case EMU_TARGET_VERA:
        return emu_vera_access(&machine->vera,(uint8_t)(address&31u),access->direction,&access->data);
    case EMU_TARGET_GPIO:
        return emu_gpio_access(&machine->gpio,(uint8_t)(address&31u),access->direction,&access->data);
    case EMU_TARGET_NONE: return EMU_UNMAPPED;
    default: return EMU_UNIMPLEMENTED;
    }
}

emu_result emu_machine_peek(const emu_machine *machine, emu_space space,
                            uint16_t address, uint8_t *data)
{
    emu_target target = emu_board_decode(machine->board,
        machine->mmu.rom_disabled, space, address, EMU_READ);
    if (target == EMU_TARGET_RAM) {
        *data = machine->ram[emu_mmu_ram_address(&machine->mmu, address)];
        return EMU_OK;
    }
    if (target == EMU_TARGET_ROM) {
        *data = machine->rom[address & 0x7fffu];
        return EMU_OK;
    }
    if (target == EMU_TARGET_UART) {
        *data = emu_uart_peek(&machine->uart, (uint8_t)(address & 7u));
        return EMU_OK;
    }
    if (target == EMU_TARGET_VERA)
        return emu_vera_peek(&machine->vera,(uint8_t)(address&31u),data);
    if (target == EMU_TARGET_GPIO) { *data=emu_gpio_peek(&machine->gpio,(uint8_t)(address&31u)); return EMU_OK; }
    return target == EMU_TARGET_NONE ? EMU_UNMAPPED : EMU_UNIMPLEMENTED;
}
