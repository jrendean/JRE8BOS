#include "jre8emu/mmu.h"

void emu_mmu_reset(emu_mmu *mmu)
{
    mmu->rom_disabled = false;
    mmu->bank_enabled = false;
    mmu->bank = 0;
}

void emu_mmu_write(emu_mmu *mmu, uint8_t data)
{
    mmu->rom_disabled = mmu->rom_disabled || (data & 1u) != 0;
    mmu->bank = (uint8_t)((data >> 1) & 31u);
    mmu->bank_enabled = (data & 0x40u) != 0;
}

uint32_t emu_mmu_ram_address(const emu_mmu *mmu, uint16_t address)
{
    if (mmu->bank_enabled && (address & 0xc000u) == 0x4000u)
        return (uint32_t)mmu->bank * 0x4000u + (address & 0x3fffu);
    return address;
}
