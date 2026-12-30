; AX -> 144 packed scanlines or NULL. DATA1 selects the mask, DATA0
; writes two inks. First ink wins the set bits, the last different
; ink fills the rest (an edge cell may include a third colour).
.export _rc_pattern_column
.importzp ptr1,tmp1,tmp2,tmp3
.segment "CODE"
.proc _rc_pattern_column
        sta ptr1
        stx ptr1+1
        ldx #18
        ora ptr1+1
        bne begin
        bra clear
begin:
        ldy #0
cell:   lda (ptr1),y
        sta tmp1
        sta tmp2
        iny
        ; With both inks equal, mask 255 also represents a solid cell.
        ; One initial 1 and seven equality bits make the glyph index.
        lda #1
        sta tmp3
        .repeat 7
        lda (ptr1),y
        cmp tmp1
        beq :+
        sta tmp2
        clc
:       rol tmp3
        iny
        .endrepeat
        lda tmp3
        sta $FE64
        lda tmp2
        and #240
        sta tmp2
        lda tmp1
        and #15
        ora tmp2
        sta $FE63
        dex
        bne cell
        rts
clear:  sta $FE63
        dex
        bne clear
        rts
.endproc
