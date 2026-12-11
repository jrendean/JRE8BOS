; Test adapter to the actual production fraction leaf. AX -> {frac,delta16}.
.export _rc_fraction_test
.import rc_fraction_6502
.importzp ptr1
.segment "CODE"
.proc _rc_fraction_test
        sta ptr1
        stx ptr1+1
        ldy #0
        lda (ptr1),y
        pha
        iny
        lda (ptr1),y
        tax
        iny
        lda (ptr1),y
        sta ptr1+1
        stx ptr1
        pla
        jmp rc_fraction_6502
.endproc
