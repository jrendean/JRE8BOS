#ifndef JRE8EMU_AVR_H
#define JRE8EMU_AVR_H
#include "bus.h"

/* ATtiny861A digital execution tier. PC is a word address. Instructions
 * commit at their scheduled boundary; cycle counts use the AVRe column. */
typedef struct emu_avr {
    uint8_t flash[8192],data[608],external[2];
    uint16_t pc;
    uint64_t cycle;
    uint8_t irq_delay;
    emu_result fault;
    void (*pins_changed)(void *context,unsigned port,uint8_t before,uint8_t after);
    void *context;
} emu_avr;
void emu_avr_init(emu_avr *avr);
emu_result emu_avr_step(emu_avr *avr);
void emu_avr_drive(emu_avr *avr,unsigned port,unsigned bit,bool high);
uint8_t emu_avr_read(emu_avr *avr,unsigned address);
void emu_avr_write(emu_avr *avr,unsigned address,uint8_t value);
#endif
