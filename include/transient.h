#ifndef TRANSIENT_H
#define TRANSIENT_H

#define TRANSIENT_CMDLINE_MAX 96

#if defined(_Z80)
#define TRANSIENT_CMDLINE_ADDR 0xBF80
#elif defined(_6502)
#define TRANSIENT_CMDLINE_ADDR 0x5F80
#else
#define TRANSIENT_CMDLINE_ADDR 0xA000
#endif

#define transient_command_line ((char*)TRANSIENT_CMDLINE_ADDR)

#endif
