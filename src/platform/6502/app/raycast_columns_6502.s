; Private fastcall AX=144 source bytes; shared C configures both VERA ports.
; Four byte pairs per branch, one RAM load per pair. No indexed IO stores.
.export _rc_column_pair_span
.import _rc_column_half
.importzp ptr1
.ifndef RC_COLUMN_HALF_GROUP
RC_COLUMN_HALF_GROUP = 1
.endif
.segment "CODE"
.proc _rc_column_pair_span
        sta ptr1
        stx ptr1+1
        ldy #0
        lda _rc_column_half
        bne half
        ldx #36
loop:   .repeat 4
        lda (ptr1),y
        sta $FE63
        sta $FE64
        iny
        .endrepeat
        dex
        bne loop
        rts
half:   ldx #(72/RC_COLUMN_HALF_GROUP)
hloop:  .repeat ::RC_COLUMN_HALF_GROUP
        lda (ptr1),y
        sta $FE63
        sta $FE64
        iny
        iny
        .endrepeat
        dex
        bne hloop
        rts
.endproc
