.export _boot_services

.import _platform_console_init
.import _platform_console_getc
.import _platform_console_putc
.import _vera_init
.import _vera_putc
.import _platform_vera_write_reg
.import _platform_vera_read_reg
.import _system_run_program
.import _dump_registers

.segment "BOOTVEC"

_boot_services:
        .word   $0004
        .word   _platform_console_init
        .word   _platform_console_getc
        .word   _platform_console_putc
        .word   _vera_init
        .word   _vera_putc
        .word   _platform_vera_write_reg
        .word   _platform_vera_read_reg
        .word   _system_run_program
        .word   _dump_registers
