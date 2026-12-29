; cc65 fastcall equivalents of the single-precision helpers in basic_real.c.
; The low two bytes of a long travel in AX, the high two in sreg.
.export _significand, _shift, _pack, _basic_order
.importzp c_sp, sreg, ptr1, ptr2, ptr3, tmp1, tmp2
.import incsp8, incsp4
.code

_significand:
        stz sreg+1
        pha
        lda sreg
        ora #$80
        sta sreg
        pla
        ldy #3
loop:   asl
        pha
        txa
        rol
        tax
        pla
        rol sreg
        rol sreg+1
        dey
        bne loop
        rts

_shift:
        lsr sreg+1
        ror sreg
        pha
        txa
        ror
        tax
        pla
        ror
        bcc :+
        ora #1                  ; sticky low bit
:       rts

; Convert a signed 16-bit integer. Unsigned negation also covers -32768.
.export _basic_from_int, _basic_to_int
.import _basic_from_magnitude, negax
_basic_from_int:
        cpx #$80
        bcc positive
        jsr negax
        jsr positive
        smb7 sreg
        rts
positive:
        stz sreg
        stz sreg+1
        jmp _basic_from_magnitude

; basic_to_int(value, out): normalize to a 16-bit magnitude in ptr2:ptr1+1.
; ptr1 keeps the discarded fraction until we round to nearest, ties to even.
_basic_to_int:
        sta ptr3
        stx ptr3+1
        ldy #3
        lda (c_sp),y
        cmp #145
        bcs overflow
        cmp #128
        bcc small
        tax
        dey
        lda (c_sp),y
        sta tmp1
        ora #$80
        sta ptr2
        dey
        lda (c_sp),y
        sta ptr1+1
        lda (c_sp)
        sta ptr1
        stz tmp2
align:  cpx #144
        beq round
        lsr ptr2
        ror ptr1+1
        ror ptr1
        bcc :+
        inc tmp2
:       inx
        bra align
round:  lda ptr1
        cmp #$80
        bcc sign
        bne increment
        lda tmp2
        bne increment
        bbr0 ptr1+1,sign
increment:
        inc ptr1+1
        bne sign
        inc ptr2
        beq overflow
sign:   lda ptr1+1
        ldx ptr2
        bit tmp1
        bpl check
        jsr negax
        cpx #$80
        bcs write
        cpx #0
        bne overflow
        cmp #0
        beq write
overflow:
        lda #2
        jmp incsp4
small:  lda #0
        tax
check:  cpx #$80
        bcs overflow
write:  sta (ptr3)
        txa
        ldy #1
        sta (ptr3),y
        lda #0
        jmp incsp4

; pack(out, magnitude, exponent, negative). Three low bits are for rounding.
; ptr1:ptr2 holds the 27-bit magnitude. Update out only on success.
_pack:
        sta tmp1
        ldy #7
        lda (c_sp),y
        sta ptr3+1
        dey
        lda (c_sp),y
        sta ptr3
        ldy #3
        lda (c_sp),y
        sta ptr1+1
        dey
        lda (c_sp),y
        sta ptr1
        ldy #4
        lda (c_sp),y
        sta ptr2
        iny
        lda (c_sp),y
        sta ptr2+1
        ora ptr2
        ora ptr1+1
        ora ptr1
        beq zero
        lda (c_sp)
        sta tmp2
        ldy #1
        lda (c_sp),y
        tax
normalize:
        lda ptr2+1
        cmp #4
        bcs normalized
        asl ptr1
        rol ptr1+1
        rol ptr2
        rol ptr2+1
        lda tmp2
        bne :+
        dex
:       dec tmp2
        bra normalize
normalized:
        cmp #8
        bcc rounded
        jsr right
        bcc :+
        smb0 ptr1
:       jsr bump
rounded:
        txa
        bmi zero
        bne range
        lda tmp2
        beq zero
        lda ptr1
        and #7
        cmp #4
        bcc ready
        bne up
        bbr3 ptr1,ready          ; exact tie, keep the even neighbor
up:     clc
        lda ptr1
        adc #8
        sta ptr1
        bcc ready
        inc ptr1+1
        bne ready
        inc ptr2
        bne ready
        inc ptr2+1
        bbr3 ptr2+1,ready
        jsr right
        jsr bump
ready:  txa
        bmi zero
        bne range
        lda tmp2
        beq zero
        jsr right
        jsr right
        jsr right
        lda tmp1
        bne store
        rmb7 ptr2
        bra store
zero:   stz ptr1
        stz ptr1+1
        stz ptr2
        stz tmp2
store:  lda ptr1
        sta (ptr3)
        ldy #1
        lda ptr1+1
        sta (ptr3),y
        iny
        lda ptr2
        sta (ptr3),y
        iny
        lda tmp2
        sta (ptr3),y
        lda #0
        jmp incsp8
range:  lda #2                   ; BASIC_RANGE
        jmp incsp8
bump:   inc tmp2
        bne :+
        inx
:       rts
right:  lsr ptr2+1
        ror ptr2
        ror ptr1+1
        ror ptr1
        rts

; Compare sign first, then unsigned bytes from exponent down. Reverse the
; unsigned result for two negative values.
_basic_order:
        sta ptr1
        stx ptr1+1
        lda sreg
        sta ptr2
        lda sreg+1
        sta ptr2+1
        ldy #2
        lda (c_sp),y
        eor ptr2
        bmi signs
        iny
compare:
        lda (c_sp),y
        cmp ptr1,y
        bne different
        dey
        bpl compare
        lda #0
        bra done
different:
        lda #0
        rol
        bit ptr2
        bpl result
        eor #1
        bra result
signs:  lda ptr2
        asl
        lda #0
        rol
result: asl
        dec
done:   ldx #0                  ; cc65 promotes the signed result in AX
        cmp #$80
        bcc :+
        dex
:       jmp incsp4
