#ifndef JRE8EMU_RTC_H
#define JRE8EMU_RTC_H
#include "bus.h"
typedef struct {
    emu_tick now, trim_phase;
    int64_t fraction;
    uint8_t regs[96], pointer, byte, bits, phase, ack_stage;
    uint8_t read_latch[32];
    bool scl, sda, drive_low, addressed, reading, expect_pointer, ack;
    bool main_power, battery_power;
} emu_rtc;
void emu_rtc_init(emu_rtc *rtc);
void emu_rtc_bus_reset(emu_rtc *rtc);
void emu_rtc_advance(emu_rtc *rtc, emu_tick until);
void emu_rtc_lines(emu_rtc *rtc, bool scl_release, bool sda_release);
/* Explicit power domains; no connection to CPU reset or host wall-clock time. */
void emu_rtc_power(emu_rtc *rtc, bool main_power, bool battery_power);
bool emu_rtc_mfp(const emu_rtc *rtc);
#endif
