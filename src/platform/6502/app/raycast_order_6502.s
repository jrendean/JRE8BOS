; C fastcall byte -> byte. Compact exact center-out pair permutation.
.export _rc_render_column
.importzp tmp1
.segment "CODE"
.proc _rc_render_column
        pha
        lsr a
        lsr a
        bcs right
        asl a
        eor #$FF
        clc
        adc #39
        bra pair
right:  asl a
        clc
        adc #40
pair:   sta tmp1
        pla
        and #1
        clc
        adc tmp1
        ldx #0
        rts
.endproc
