#ifndef JRE8EMU_RTC_H
#define JRE8EMU_RTC_H
#include "bus.h"
typedef struct {
    emu_tick now, fraction;
    uint8_t regs[96], pointer, byte, bits, phase, ack_stage;
    bool scl, sda, drive_low, addressed, reading, expect_pointer, ack;
} emu_rtc;
void emu_rtc_init(emu_rtc *rtc);
void emu_rtc_bus_reset(emu_rtc *rtc);
void emu_rtc_advance(emu_rtc *rtc, emu_tick until);
void emu_rtc_lines(emu_rtc *rtc, bool scl_release, bool sda_release);
#endif
