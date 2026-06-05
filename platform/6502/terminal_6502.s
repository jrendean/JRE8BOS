.export _terminal_init_asm
.export _terminal_getc_asm
.export _terminal_putc_asm

; Replace with your UART routines

_terminal_init_asm:
    rts

_terminal_getc_asm:
    ; blocking read
    lda $F000      ; example UART data register
    rts

_terminal_putc_asm:
    ; char in A (cc65 fastcall)
    sta $F001      ; example UART TX register
    rts