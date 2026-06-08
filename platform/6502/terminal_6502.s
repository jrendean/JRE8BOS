.export _terminal_init_asm
.export _terminal_getc_asm
.export _terminal_putc_asm

.include "io.inc"

_terminal_init_asm:
    pha             ; save A
    lda #(ACIA_PARITY_DISABLE | ACIA_ECHO_ENABLE | ACIA_TX_INT_DISABLE_RTS_LOW | ACIA_RX_INT_DISABLE | ACIA_DTR_LOW)
    sta ACIA1_COMMAND     ; write the commands to the ACIA Command register
    lda #(ACIA_STOP_BITS_1 | ACIA_DATA_BITS_8 | ACIA_CLOCK_INT | ACIA_BAUD_19200)
    sta ACIA1_CONTROL     ; write the commands to the ACIA Control register
    pla             ; restore A
    rts             ; return

_terminal_getc_asm:
    lda ACIA1_STATUS     ; load the ACIA Status register in to A
    and #ACIA_STATUS_RX_FULL ; and with the bits for a fill receive register
    beq _terminal_getc_asm   ; if the contents of A == 0 then branch to _console_read_char
    lda ACIA1_DATA       ; load the ACIA Data register in to A
    rts            ; return

_terminal_putc_asm:
    pha             ; save A
  @wait_tx_empty:
    lda ACIA1_STATUS      ; load the ACIA Status register in to A
    and #ACIA_STATUS_TX_EMPTY ; and with the bits for an empty transmit register
    beq @wait_tx_empty    ; if the contents of A == 0 branch to _console_write_char
    pla             ; restore A
    sta ACIA1_DATA      ; write A to ACIA Data register
    ;;pha
    ;;WDC 65C51 delay bug fix
    ;lda #1
    ;jsr delay_ms
    ;;pla
    rts             ; return