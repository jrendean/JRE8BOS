#ifndef BDOS_H
#define BDOS_H

#include "os.h"

#define BDOS_ABI_VERSION OS_ABI_VERSION

#define BDOS_FN_GET_VERSION  0x00
#define BDOS_FN_CONSOLE_PUTC 0x01
#define BDOS_FN_CONSOLE_PUTS 0x02
#define BDOS_FN_GET_CMDLINE  0x10
#define BDOS_FN_EXIT         0x40

unsigned int bdos_get_version(void);
const char* bdos_get_command_line(void);
void bdos_console_putc(char c);
void bdos_console_puts(const char* s);
void bdos_exit(unsigned char code);
void bdos_exit_success(void);

/* Compatibility names for older app/startup code. */
#define app_console_putc bdos_console_putc
#define app_console_puts bdos_console_puts
#define app_exit bdos_exit
#define app_exit_success bdos_exit_success

#endif
