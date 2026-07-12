PUBLIC _bdos_get_version
PUBLIC _bdos_get_command_line
PUBLIC _bdos_console_putc
PUBLIC _bdos_console_puts
PUBLIC _bdos_exit
PUBLIC _bdos_exit_success
PUBLIC _app_console_putc
PUBLIC _app_console_puts
PUBLIC _app_exit
PUBLIC _app_exit_success

OS_CALL_ADDR EQU 0xBF40
BDOS_FN_GET_VERSION EQU 0x00
BDOS_FN_CONSOLE_PUTC EQU 0x01
BDOS_FN_CONSOLE_PUTS EQU 0x02
BDOS_FN_GET_CMDLINE EQU 0x10
BDOS_FN_EXIT EQU 0x40

SECTION code_compiler

_bdos_get_version:
        ld      hl,0
        ld      a,BDOS_FN_GET_VERSION
        call    OS_CALL_ADDR
        ret

_bdos_get_command_line:
        ld      hl,0
        ld      a,BDOS_FN_GET_CMDLINE
        call    OS_CALL_ADDR
        ret

_bdos_console_putc:
_app_console_putc:
        push    ix
        ld      ix,0
        add     ix,sp
        ld      l,(ix+4)
        ld      h,0
        ld      a,BDOS_FN_CONSOLE_PUTC
        call    OS_CALL_ADDR
        pop     ix
        ret

_bdos_console_puts:
_app_console_puts:
        push    ix
        ld      ix,0
        add     ix,sp
        ld      l,(ix+4)
        ld      h,(ix+5)
        ld      a,BDOS_FN_CONSOLE_PUTS
        call    OS_CALL_ADDR
        pop     ix
        ret

_bdos_exit:
_app_exit:
        push    ix
        ld      ix,0
        add     ix,sp
        ld      l,(ix+4)
        ld      h,0
        ld      a,BDOS_FN_EXIT
        call    OS_CALL_ADDR
        pop     ix
        ret

_bdos_exit_success:
_app_exit_success:
        ld      l,0
        ld      h,0
        ld      a,BDOS_FN_EXIT
        call    OS_CALL_ADDR
        ret
