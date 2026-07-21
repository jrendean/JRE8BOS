.export _os_machine_call_entry
.import _console_putc
.import _console_puts
.import _os_transient_return_code
.importzp ptr1

OS_ABI_VERSION = $000E
TRANSIENT_CMDLINE_ADDR = $8080

BDOS_FN_GET_VERSION = $00
BDOS_FN_CONSOLE_PUTC = $01
BDOS_FN_CONSOLE_PUTS = $02
BDOS_FN_GET_CMDLINE = $10
BDOS_FN_EXIT = $40

.segment "CODE"

_os_machine_call_entry:
        cmp     #BDOS_FN_GET_VERSION
        beq     os_get_version
        cmp     #BDOS_FN_CONSOLE_PUTC
        beq     os_console_putc
        cmp     #BDOS_FN_CONSOLE_PUTS
        beq     os_console_puts
        cmp     #BDOS_FN_GET_CMDLINE
        beq     os_get_cmdline
        cmp     #BDOS_FN_EXIT
        beq     os_exit
        lda     #$FF
        tax
        rts

os_get_version:
        lda     #<OS_ABI_VERSION
        ldx     #>OS_ABI_VERSION
        rts

os_get_cmdline:
        lda     #<TRANSIENT_CMDLINE_ADDR
        ldx     #>TRANSIENT_CMDLINE_ADDR
        rts

os_console_putc:
        txa
        jsr     _console_putc
        lda     #$00
        tax
        rts

os_console_puts:
        stx     ptr1
        sty     ptr1+1
        lda     ptr1
        ldx     ptr1+1
        jsr     _console_puts
        lda     #$00
        tax
        rts

os_exit:
        txa
        sta     _os_transient_return_code
        ldx     #$00
        rts
