#ifndef PLATFORM_RTC_TIMESTAMP_H
#define PLATFORM_RTC_TIMESTAMP_H

#if defined(_6502)
unsigned char __fastcall__ platform_rtc_read_time_registers(unsigned char* registers);
#else
unsigned char platform_rtc_read_time_registers(unsigned char* registers) __z88dk_fastcall;
#endif

#endif
