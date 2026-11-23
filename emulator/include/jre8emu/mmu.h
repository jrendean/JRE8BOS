#ifndef JRE8EMU_MMU_H
#define JRE8EMU_MMU_H

#include "bus.h"

#define EMU_RAM_SIZE (512u * 1024u)
#define EMU_ROM_SIZE (32u * 1024u)
typedef struct {
    bool rom_disabled;
    bool bank_enabled;
    uint8_t bank;
} emu_mmu;

void emu_mmu_reset(emu_mmu *mmu);
/* Completed selected write; electrical latch edges remain future work. */
void emu_mmu_write(emu_mmu *mmu, uint8_t data);
/* Call only after the CPU-local decoder has selected SRAM. */
uint32_t emu_mmu_ram_address(const emu_mmu *mmu, uint16_t address);

#endif
