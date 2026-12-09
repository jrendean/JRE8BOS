; Exact unsigned reciprocal: denominator AX, quotient AX; zero saturates.
; Fixed dividend $FFFF, restoring division with an explicit 17th remainder bit.
.export _rc_reciprocal
.importzp ptr1,ptr2,ptr3
.segment "CODE"
.proc _rc_reciprocal
        sta ptr1
        stx ptr1+1
        ora ptr1+1
        beq zero
        stz ptr2
        stz ptr2+1
        lda #$ff
        sta ptr3
        sta ptr3+1
        lda ptr1+1
        beq small
        ldx #16
divide: asl ptr3
        rol ptr3+1
        rol ptr2
        rol ptr2+1
        bcs subtract
        lda ptr2+1
        cmp ptr1+1
        bcc next
        bne subtract
        lda ptr2
        cmp ptr1
        bcc next
subtract:
        sec
        lda ptr2
        sbc ptr1
        sta ptr2
        lda ptr2+1
        sbc ptr1+1
        sta ptr2+1
        inc ptr3
next:   dex
        bne divide
        lda ptr3
        ldx ptr3+1
        rts
; One-byte divisors need only an eight-bit remainder plus carry.
small:  ldx #16
small_divide:
        asl ptr3
        rol ptr3+1
        rol ptr2
        bcs small_subtract
        lda ptr2
        cmp ptr1
        bcc small_next
small_subtract:
        sec
        lda ptr2
        sbc ptr1
        sta ptr2
        inc ptr3
small_next:
        dex
        bne small_divide
        lda ptr3
        ldx ptr3+1
        rts
zero:   lda #$ff
        tax
        rts
.endproc
