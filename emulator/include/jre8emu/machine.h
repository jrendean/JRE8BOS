#ifndef JRE8EMU_MACHINE_H
#define JRE8EMU_MACHINE_H

#include "board.h"
#include "mmu.h"
#include "uart.h"
#include "vera.h"
#include "gpio.h"

typedef struct {
    const emu_board *board;
    emu_tick now;
    emu_mmu mmu;
    emu_uart uart;
    emu_vera vera;
    emu_gpio gpio;
    bool uart_irq_connected; /* Polling-board default: UART IRQ is disconnected. */
    bool vera_irq_connected; /* Current wiring: unused. Device flags still run. */
    uint8_t ram[EMU_RAM_SIZE];
    uint8_t rom[EMU_ROM_SIZE];
} emu_machine;

/* Caller supplies storage; initialization uses deterministic zero-filled SRAM.
 * This is a test policy, not a claim about physical power-up contents. */
void emu_machine_init(emu_machine *machine, const emu_board *board);
/* Board reset preserves RAM/ROM/time and applies the implemented device reset
 * domains; see device reset functions for retained SD/RTC state. */
void emu_machine_reset(emu_machine *machine);
void emu_machine_destroy(emu_machine *machine);
emu_result emu_machine_advance(emu_machine *machine, emu_tick until);
emu_result emu_machine_access(emu_machine *machine, emu_bus_access *access);
emu_result emu_machine_peek(const emu_machine *machine, emu_space space,
                            uint16_t address, uint8_t *data);

#endif
