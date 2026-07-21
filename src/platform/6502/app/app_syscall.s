.export _bdos_get_version
.export _bdos_get_command_line
.export _bdos_console_putc
.export _bdos_console_puts
.export _bdos_exit
.export _bdos_exit_success
.export _app_console_putc
.export _app_console_puts
.export _app_exit
.export _app_exit_success
.importzp ptr1

OS_CALL_ADDR = $8078
BDOS_FN_GET_VERSION = $00
BDOS_FN_CONSOLE_PUTC = $01
BDOS_FN_CONSOLE_PUTS = $02
BDOS_FN_GET_CMDLINE = $10
BDOS_FN_EXIT = $40

.segment "CODE"

_bdos_get_version:
        lda     #BDOS_FN_GET_VERSION
        jsr     OS_CALL_ADDR
        rts

_bdos_get_command_line:
        lda     #BDOS_FN_GET_CMDLINE
        jsr     OS_CALL_ADDR
        rts

_bdos_console_putc:
_app_console_putc:
        tax
        lda     #BDOS_FN_CONSOLE_PUTC
        jsr     OS_CALL_ADDR
        rts

_bdos_console_puts:
_app_console_puts:
        sta     ptr1
        stx     ptr1+1
        ldx     ptr1
        ldy     ptr1+1
        lda     #BDOS_FN_CONSOLE_PUTS
        jsr     OS_CALL_ADDR
        rts

_bdos_exit:
_app_exit:
        tax
        lda     #BDOS_FN_EXIT
        jsr     OS_CALL_ADDR
        rts

_bdos_exit_success:
_app_exit_success:
        lda     #$00
        jmp     _bdos_exit
