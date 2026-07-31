.export _mos6502_vera_sd_read_data_block
.importzp ptr1, ptr2

VERA_SPI_DATA = $FE7E
VERA_SPI_CTRL = $FE7F
VERA_SPI_BUSY = $80

.segment "CODE"

; unsigned char mos6502_vera_sd_read_data_block(unsigned char* buffer)
; cc65 fastcall passes buffer in A/X. Reads one 512-byte payload into buffer.
_mos6502_vera_sd_read_data_block:
        sta     ptr1
        stx     ptr1+1
        ldx     #$02
        ldy     #$00

read_next_byte:
        lda     #$FF
        sta     VERA_SPI_DATA
        sta     ptr2
        sta     ptr2+1

wait_not_busy:
        lda     VERA_SPI_CTRL
        bpl     read_ready
        dec     ptr2
        bne     wait_not_busy
        dec     ptr2+1
        bne     wait_not_busy
        lda     #$00
        tax
        rts

read_ready:
        lda     VERA_SPI_DATA
        sta     (ptr1),y
        iny
        bne     read_next_byte
        inc     ptr1+1
        dex
        bne     read_next_byte

        lda     #$01
        ldx     #$00
        rts
