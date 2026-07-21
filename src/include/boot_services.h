#ifndef BOOT_SERVICES_H
#define BOOT_SERVICES_H

#include "platform.h"

typedef struct {
    unsigned int abi_version;
    void (*console_init)(void);
    char (*console_getc)(void);
    void (*console_putc)(char c);
    void (*vera_init)(void);
    void (*vera_putc)(char c);
    void (*vera_write_reg)(unsigned char reg, unsigned char value);
    unsigned char (*vera_read_reg)(unsigned char reg);
    void (*run_program)(unsigned int address);
    void (*dump_registers)(void);
} boot_services_table_t;

#define BOOT_SERVICES_ABI_VERSION 0x0004

extern const boot_services_table_t boot_services;

#define boot_console_init       platform_console_init
#define boot_console_getc       platform_console_getc
#define boot_console_putc       platform_console_putc
#define boot_vera_init          vera_init
#define boot_vera_putc          vera_putc
#define boot_vera_write_reg     platform_vera_write_reg
#define boot_vera_read_reg      platform_vera_read_reg
#define boot_run_program        system_run_program
#define boot_dump_registers     dump_registers

#endif
