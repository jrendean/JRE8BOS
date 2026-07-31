PUBLIC _z80_vera_sd_read_data_block

vera_spi_data   equ     $7E
vera_spi_ctrl   equ     $7F
vera_spi_busy   equ     $80

SECTION code_driver

; unsigned char z80_vera_sd_read_data_block(unsigned char* buffer)
; Reads one 512-byte SD data payload through VERA SPI into HL.
; Returns 1 on success, 0 on per-byte busy timeout.
_z80_vera_sd_read_data_block:
        ld      bc,512

read_next_byte:
        ld      a,$FF
        out     (vera_spi_data),a
        ld      de,$FFFF

wait_not_busy:
        in      a,(vera_spi_ctrl)
        and     vera_spi_busy
        jr      z,read_ready
        dec     de
        ld      a,d
        or      e
        jr      nz,wait_not_busy
        ld      hl,0
        ret

read_ready:
        in      a,(vera_spi_data)
        ld      (hl),a
        inc     hl
        dec     bc
        ld      a,b
        or      c
        jr      nz,read_next_byte

        ld      hl,1
        ret
