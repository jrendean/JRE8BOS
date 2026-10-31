.export _app_platform_bank_6502_read_asm
.export _app_platform_bank_6502_write_asm
.import _app_platform_bank_6502_address
.import _app_platform_bank_6502_control
.import _app_platform_bank_6502_value

MEMCTL = $FE00
FLAT = $01

.segment "BANKCODE"

_app_platform_bank_6502_read_asm:
        lda     _app_platform_bank_6502_address
        sta     read_byte+1
        lda     _app_platform_bank_6502_address+1
        sta     read_byte+2
        php
        sei
        lda     _app_platform_bank_6502_control
        sta     MEMCTL
read_byte:
        lda     $FFFF
        tax
        lda     #FLAT
        sta     MEMCTL
        stx     _app_platform_bank_6502_value
        plp
        rts

_app_platform_bank_6502_write_asm:
        lda     _app_platform_bank_6502_address
        sta     write_byte+1
        lda     _app_platform_bank_6502_address+1
        sta     write_byte+2
        ldx     _app_platform_bank_6502_value
        php
        sei
        lda     _app_platform_bank_6502_control
        sta     MEMCTL
        txa
write_byte:
        sta     $FFFF
        lda     #FLAT
        sta     MEMCTL
        plp
        rts
