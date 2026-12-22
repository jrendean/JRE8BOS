#ifndef JRE8EMU_DEBUG_H
#define JRE8EMU_DEBUG_H
#include "runner.h"
enum { EMU_DEBUG_CAPACITY=32 };
typedef struct { emu_space space; emu_direction direction; uint16_t first,last; } emu_watch;
typedef struct {
    emu_runner *runner; uint16_t breaks[EMU_DEBUG_CAPACITY]; emu_watch watches[EMU_DEBUG_CAPACITY];
    unsigned break_count,watch_count; bool hit;
} emu_debug;
void emu_debug_init(emu_debug *debug,emu_runner *runner);
emu_result emu_debug_run(emu_debug *debug,uint64_t max_cycles,bool instruction_step);
emu_result emu_debug_peek(const emu_debug *debug,emu_space space,uint16_t address,uint8_t *bytes,unsigned count);
/* Script commands: regs, peek memory|io ADDR COUNT, break ADDR,
 * watch memory|io read|write FIRST LAST, clear, run CYCLES, step INSTRUCTIONS.
 * Numbers accept decimal or 0x hex. No implicit mutation of inspected devices. */
emu_result emu_debug_script(emu_debug *debug,FILE *commands,FILE *output);
#endif
