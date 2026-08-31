PUBLIC _os_machine_call_entry
EXTERN _console_putc
EXTERN _console_puts
EXTERN _os_transient_return_code

OS_ABI_VERSION EQU 0x0026
TRANSIENT_CMDLINE_ADDR EQU 0xFE00

BDOS_FN_GET_VERSION EQU 0x00
BDOS_FN_CONSOLE_PUTC EQU 0x01
BDOS_FN_CONSOLE_PUTS EQU 0x02
BDOS_FN_GET_CMDLINE EQU 0x10
BDOS_FN_EXIT EQU 0x40

SECTION code_compiler

_os_machine_call_entry:
        cp      BDOS_FN_GET_VERSION
        jr      z,os_get_version
        cp      BDOS_FN_CONSOLE_PUTC
        jr      z,os_console_putc
        cp      BDOS_FN_CONSOLE_PUTS
        jr      z,os_console_puts
        cp      BDOS_FN_GET_CMDLINE
        jr      z,os_get_cmdline
        cp      BDOS_FN_EXIT
        jr      z,os_exit
        ld      hl,0xffff
        ret

os_get_version:
        ld      hl,OS_ABI_VERSION
        ret

os_get_cmdline:
        ld      hl,TRANSIENT_CMDLINE_ADDR
        ret

os_console_putc:
        push    hl
        call    _console_putc
        pop     bc
        ld      hl,0
        ret

os_console_puts:
        push    hl
        call    _console_puts
        pop     bc
        ld      hl,0
        ret

os_exit:
        ld      a,l
        ld      (_os_transient_return_code),a
        ld      h,0
        ret
