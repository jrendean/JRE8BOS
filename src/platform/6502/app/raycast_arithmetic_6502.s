; Exact unsigned reciprocal: denominator AX, quotient AX; zero saturates.
; Fixed dividend $FFFF, restoring division with an explicit 17th remainder bit.
.export _rc_reciprocal
.importzp ptr1,ptr2,ptr3
.segment "CODE"
.proc _rc_reciprocal
        cpx #1
        bne ordinary
        cmp #0
        bne ordinary
        lda #$FF
        ldx #0
        rts
ordinary:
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
.ifdef RC_RECIP_WIDE8_6502
        ; With divisor >=256, the first eight dividend bits ($FF) cannot
        ; subtract it. Resume the exact restoring divider after those rounds:
        ; remainder=$00FF, remaining dividend/quotient=$FF00, eight bits left.
        stz ptr3
        lda #$FF
        sta ptr2
        ldx #8
.else
        ldx #16
.endif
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
.ifdef RC_HEIGHT_NATIVE
.ifdef RC_HEIGHT_MEMO_6502
.segment "BSS"
height_key: .res 2
height_value: .res 1
.segment "CODE"
.endif
; Renderer-only exact clamp, AX distance -> A height, X=0. All distances
; through 455 produce height 144, avoiding division for near walls. The
; remaining reciprocal fits in one byte; clamp its low end to two. The optional
; three-byte memo above keeps one exact result. Game/aim callers continue using
; the full-precision reciprocal above.
.export _rc_wall_height
.proc _rc_wall_height
        cpx #2
        bcs divide
        cpx #0
        beq near
        cmp #200
        bcc near
divide:
.ifdef RC_HEIGHT_MEMO_6502
        cmp height_key
        bne miss
        cpx height_key+1
        bne miss
        lda height_value
        ldx #0
        rts
miss:   sta height_key
        stx height_key+1
.endif
        jsr _rc_reciprocal
        cmp #2
        bcs done
        lda #2
done:
.ifdef RC_HEIGHT_MEMO_6502
        sta height_value
.endif
        ldx #0
        rts
near:   lda #144
        ldx #0
        rts
.endproc
.endif
