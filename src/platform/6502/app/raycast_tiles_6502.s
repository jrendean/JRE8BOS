; Fastcall AX points at a packed, solid-colour wall stripe or is null.
; Caller owns VERA setup. Sample rows 1 and 5 in each of 18 cells.
.export _rc_tile_attributes
.importzp ptr1,tmp1
.segment "CODE"
.proc _rc_tile_attributes
        sta ptr1
        stx ptr1+1
        ora ptr1+1
        beq clear
        ldy #1
        ldx #18
next:   lda (ptr1),y
        and #15
        sta tmp1
        tya
        clc
        adc #4
        tay
        lda (ptr1),y
        and #240
        ora tmp1
        sta $FE63
        tya
        adc #4
        tay
        dex
        bne next
        rts
clear:  ldx #18
zero:   sta $FE63
        dex
        bne zero
        rts
.endproc
