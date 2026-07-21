#ifndef BDOS_H
#define BDOS_H

#include "os.h"

#define BDOS_ABI_VERSION OS_ABI_VERSION

#define BDOS_FN_GET_VERSION  OS_FN_GET_VERSION
#define BDOS_FN_CONSOLE_PUTC OS_FN_CONSOLE_PUTC
#define BDOS_FN_CONSOLE_PUTS OS_FN_CONSOLE_PUTS
#define BDOS_FN_GET_CMDLINE  OS_FN_GET_CMDLINE
#define BDOS_FN_EXIT         OS_FN_EXIT

unsigned int bdos_get_version(void);
const char* bdos_get_command_line(void);
void bdos_console_putc(char c);
void bdos_console_puts(const char* s);
void bdos_exit(unsigned char code);
void bdos_exit_success(void);

#endif
