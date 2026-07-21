PUBLIC _boot_services

EXTERN _platform_console_init
EXTERN _platform_console_getc
EXTERN _platform_console_putc
EXTERN _vera_init
EXTERN _vera_putc
EXTERN _platform_vera_write_reg
EXTERN _platform_vera_read_reg
EXTERN _system_run_program
EXTERN _dump_registers

SECTION code_bootsvcvec
org 0x7E00

_boot_services:
        DEFW    0x0004
        DEFW    _platform_console_init
        DEFW    _platform_console_getc
        DEFW    _platform_console_putc
        DEFW    _vera_init
        DEFW    _vera_putc
        DEFW    _platform_vera_write_reg
        DEFW    _platform_vera_read_reg
        DEFW    _system_run_program
        DEFW    _dump_registers
