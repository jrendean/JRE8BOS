.export _memory_bank_6502_read_asm
.export _memory_bank_6502_write_asm
.import _memory_bank_6502_buffer
.import _memory_bank_6502_address
.import _memory_bank_6502_control
.import _memory_bank_6502_count

MEMCTL = $FE00
FLAT = $01

.segment "CODE"

_memory_bank_6502_read_asm:
        ; Private cc65 fastcall destination in A/X; resident writable code.
        sta     read_target+1
        stx     read_target+2
        lda     _memory_bank_6502_address
        sta     read_byte+1
        lda     _memory_bank_6502_address+1
        sta     read_byte+2
        php
        sei
        lda     _memory_bank_6502_control
        sta     MEMCTL
        ldy     #$00
read_byte:
        lda     $FFFF,y
read_target:
        sta     $FFFF,y
        iny
        cpy     _memory_bank_6502_count
        bne     read_byte
        jmp     restore_flat

_memory_bank_6502_write_asm:
        lda     _memory_bank_6502_address
        sta     write_byte+1
        lda     _memory_bank_6502_address+1
        sta     write_byte+2
        php
        sei
        lda     _memory_bank_6502_control
        sta     MEMCTL
        ldy     #$00
write_loop:
        lda     _memory_bank_6502_buffer,y
write_byte:
        sta     $FFFF,y
        iny
        cpy     _memory_bank_6502_count
        bne     write_loop

restore_flat:
        lda     #FLAT
        sta     MEMCTL
        plp
        rts
