.export _platform_rtc_read_time_registers
.importzp ptr1

PPI_PB      = $FE41
PPI_PC      = $FE42
PPI_CONTROL = $FE43
PPI_MODE    = $81
SCL         = $01
SDA         = $02
SDA_IN      = $04
SCL_IN      = $08

.segment "BSS"
rtc_shadow: .res 1
rtc_byte:   .res 1
rtc_bits:   .res 1
rtc_left:   .res 1

.segment "CODE"

; Reads MCP7940N registers 00-06. Returns 1 on success, 0 on failure.
_platform_rtc_read_time_registers:
        sta     ptr1
        stx     ptr1+1
        lda     PPI_PB
        sta     rtc_shadow
        lda     #PPI_MODE
        sta     PPI_CONTROL
        lda     rtc_shadow
        ora     #(SCL | SDA)
        sta     rtc_shadow
        sta     PPI_PB
        jsr     i2c_start
        bcc     failed
        lda     #$DE
        jsr     i2c_write
        bcc     failed_stop
        lda     #$00
        jsr     i2c_write
        bcc     failed_stop
        jsr     i2c_start
        bcc     failed_stop
        lda     #$DF
        jsr     i2c_write
        bcc     failed_stop
        lda     #7
        sta     rtc_left
        ldy     #0
read_register:
        jsr     i2c_read
        bcc     failed_stop
        sta     (ptr1),y
        iny
        dec     rtc_left
        bne     read_register
        jsr     i2c_stop
        lda     #1
        ldx     #0
        rts
failed_stop:
        jsr     i2c_stop
failed:
        lda     #0
        tax
        rts

delay:
        ldx     #32
delay_loop:
        lda     PPI_PC
        dex
        bne     delay_loop
        rts

scl_high:
        lda     rtc_shadow
        ora     #SCL
        sta     rtc_shadow
        sta     PPI_PB
        ldx     #$FF
scl_wait:
        lda     PPI_PC
        and     #SCL_IN
        bne     scl_ready
        dex
        bne     scl_wait
        clc
        rts
scl_ready:
        jsr     delay
        sec
        rts

scl_low:
        lda     rtc_shadow
        and     #($FF-SCL)
        sta     rtc_shadow
        sta     PPI_PB
        rts
sda_release:
        lda     rtc_shadow
        ora     #SDA
        sta     rtc_shadow
        sta     PPI_PB
        rts
sda_low:
        lda     rtc_shadow
        and     #($FF-SDA)
        sta     rtc_shadow
        sta     PPI_PB
        rts

i2c_start:
        jsr     sda_release
        jsr     scl_high
        bcc     start_failed
        lda     PPI_PC
        and     #SDA_IN
        beq     start_busy
        jsr     sda_low
        jsr     delay
        jsr     scl_low
        sec
start_failed:
        rts
start_busy:
        clc
        rts

i2c_stop:
        jsr     sda_low
        jsr     delay
        jsr     scl_high
        jsr     sda_release
        jsr     delay
        rts

i2c_write:
        sta     rtc_byte
        lda     #8
        sta     rtc_bits
write_bit:
        asl     rtc_byte
        bcc     write_zero
        jsr     sda_release
        jmp     write_clock
write_zero:
        jsr     sda_low
write_clock:
        jsr     delay
        jsr     scl_high
        bcc     write_failed
        jsr     scl_low
        dec     rtc_bits
        bne     write_bit
        jsr     sda_release
        jsr     delay
        jsr     scl_high
        bcc     write_failed
        lda     PPI_PC
        and     #SDA_IN
        php
        jsr     scl_low
        plp
        bne     write_failed
        sec
        rts
write_failed:
        clc
        rts

i2c_read:
        jsr     sda_release
        lda     #0
        sta     rtc_byte
        lda     #8
        sta     rtc_bits
read_bit:
        jsr     delay
        jsr     scl_high
        bcc     read_failed
        asl     rtc_byte
        lda     PPI_PC
        and     #SDA_IN
        beq     read_low
        inc     rtc_byte
read_low:
        jsr     scl_low
        dec     rtc_bits
        bne     read_bit
        lda     rtc_left
        cmp     #1
        beq     read_nack
        jsr     sda_low
        jmp     read_ack_clock
read_nack:
        jsr     sda_release
read_ack_clock:
        jsr     delay
        jsr     scl_high
        bcc     read_failed
        jsr     scl_low
        jsr     sda_release
        lda     rtc_byte
        sec
        rts
read_failed:
        clc
        rts
