#ifndef JRE8EMU_BUS_H
#define JRE8EMU_BUS_H

#include <stdbool.h>
#include <stdint.h>

/* Tick is an integer virtual timestamp; clock ratios are not selected yet.
 * This transaction describes a completed access, not a CPU pin/phase engine. */
typedef uint64_t emu_tick;
typedef enum { EMU_MEMORY, EMU_IO } emu_space;
typedef enum { EMU_READ, EMU_WRITE } emu_direction;
typedef enum {
    EMU_OK, EMU_UNIMPLEMENTED, EMU_UNMAPPED, EMU_BAD_TIME,
    EMU_INVALID, EMU_OVERFLOW, EMU_IO_ERROR
} emu_result;

typedef struct {
    emu_tick tick;
    uint32_t address;
    emu_space space;
    emu_direction direction;
    uint8_t data;
} emu_bus_access;

/* Inspection must not advance time, acknowledge interrupts, or drain FIFOs. */
typedef struct {
    void *context;
    emu_result (*access)(void *context, emu_bus_access *access);
    emu_result (*peek)(const void *context, emu_space space,
                       uint32_t address, uint8_t *data);
    void (*advance_to)(void *context, emu_tick tick);
    void (*reset)(void *context, emu_tick tick);
} emu_device;

#endif
