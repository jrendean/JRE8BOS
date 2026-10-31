PUBLIC _platform_rtc_read_time_registers

ppi_pb      equ $41
ppi_pc      equ $42
ppi_control equ $43
ppi_mode    equ $81
scl         equ $01
sda         equ $02
sda_in      equ $04
scl_in      equ $08

SECTION bss_driver
rtc_ptr:    defw 0
rtc_shadow: defb 0
rtc_byte:   defb 0
rtc_bits:   defb 0
rtc_left:   defb 0

SECTION code_driver

; HL points to a seven-byte destination. Returns HL=1 on success, HL=0 on error.
_platform_rtc_read_time_registers:
        ld      (rtc_ptr),hl
        in      a,(ppi_pb)
        ld      (rtc_shadow),a
        ld      a,ppi_mode
        out     (ppi_control),a
        ld      a,(rtc_shadow)
        or      scl | sda
        ld      (rtc_shadow),a
        out     (ppi_pb),a
        call    i2c_start
        jr      nc,failed
        ld      a,$DE
        call    i2c_write
        jr      nc,failed_stop
        xor     a
        call    i2c_write
        jr      nc,failed_stop
        call    i2c_start
        jr      nc,failed_stop
        ld      a,$DF
        call    i2c_write
        jr      nc,failed_stop
        ld      a,7
        ld      (rtc_left),a
read_register:
        call    i2c_read
        jr      nc,failed_stop
        ld      hl,(rtc_ptr)
        ld      (hl),a
        inc     hl
        ld      (rtc_ptr),hl
        ld      a,(rtc_left)
        dec     a
        ld      (rtc_left),a
        jr      nz,read_register
        call    i2c_stop
        ld      hl,1
        ret
failed_stop:
        call    i2c_stop
failed:
        ld      hl,0
        ret

delay:
        ld      b,32
delay_loop:
        in      a,(ppi_pc)
        djnz    delay_loop
        ret

scl_high:
        ld      a,(rtc_shadow)
        or      scl
        ld      (rtc_shadow),a
        out     (ppi_pb),a
        ld      b,$FF
scl_wait:
        in      a,(ppi_pc)
        and     scl_in
        jr      nz,scl_ready
        djnz    scl_wait
        or      a
        ret
scl_ready:
        call    delay
        scf
        ret

scl_low:
        ld      a,(rtc_shadow)
        and     $FE
        ld      (rtc_shadow),a
        out     (ppi_pb),a
        ret
sda_release:
        ld      a,(rtc_shadow)
        or      sda
        ld      (rtc_shadow),a
        out     (ppi_pb),a
        ret
sda_low:
        ld      a,(rtc_shadow)
        and     $FD
        ld      (rtc_shadow),a
        out     (ppi_pb),a
        ret

i2c_start:
        call    sda_release
        call    scl_high
        ret     nc
        in      a,(ppi_pc)
        and     sda_in
        ret     z
        call    sda_low
        call    delay
        call    scl_low
        scf
        ret

i2c_stop:
        call    sda_low
        call    delay
        call    scl_high
        call    sda_release
        call    delay
        ret

i2c_write:
        ld      (rtc_byte),a
        ld      a,8
        ld      (rtc_bits),a
write_bit:
        ld      a,(rtc_byte)
        add     a,a
        ld      (rtc_byte),a
        jr      nc,write_zero
        call    sda_release
        jr      write_clock
write_zero:
        call    sda_low
write_clock:
        call    delay
        call    scl_high
        jr      nc,write_failed
        call    scl_low
        ld      a,(rtc_bits)
        dec     a
        ld      (rtc_bits),a
        jr      nz,write_bit
        call    sda_release
        call    delay
        call    scl_high
        jr      nc,write_failed
        in      a,(ppi_pc)
        and     sda_in
        push    af
        call    scl_low
        pop     af
        jr      nz,write_failed
        scf
        ret
write_failed:
        or      a
        ret

i2c_read:
        call    sda_release
        xor     a
        ld      (rtc_byte),a
        ld      a,8
        ld      (rtc_bits),a
read_bit:
        call    delay
        call    scl_high
        jr      nc,read_failed
        ld      a,(rtc_byte)
        add     a,a
        ld      (rtc_byte),a
        in      a,(ppi_pc)
        and     sda_in
        jr      z,read_low
        ld      a,(rtc_byte)
        inc     a
        ld      (rtc_byte),a
read_low:
        call    scl_low
        ld      a,(rtc_bits)
        dec     a
        ld      (rtc_bits),a
        jr      nz,read_bit
        ld      a,(rtc_left)
        cp      1
        jr      z,read_nack
        call    sda_low
        jr      read_ack_clock
read_nack:
        call    sda_release
read_ack_clock:
        call    delay
        call    scl_high
        jr      nc,read_failed
        call    scl_low
        call    sda_release
        ld      a,(rtc_byte)
        scf
        ret
read_failed:
        or      a
        ret
