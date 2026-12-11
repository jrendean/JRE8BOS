; C fastcall rc_project(p,x,y,depth*,lateral*): lateral* AX, 8 stack bytes.
; Signed 24-bit exact products: map deltas <=4096, coefficients <=256.
; Add full products before truncating toward zero. Nonreentrant, no IO.
; Caller scratch ZP only, regbank untouched. Cached angle reset with BSS.
.export _rc_project
.ifndef RC_SINE_NATIVE
.import _rc_sin
.endif
.import incsp8
.importzp c_sp,ptr1,ptr2,ptr3,tmp1,tmp2,tmp3
.segment "BSS"
dx: .res 2
dy: .res 2
cosine: .res 2
sine: .res 2
key: .res 1
depth: .res 2
side: .res 2
sum: .res 3
.segment "CODE"
.proc _rc_project
        sta side
        stx side+1
        ldy #0
        lda (c_sp),y
        sta depth
        iny
        lda (c_sp),y
        sta depth+1
        ldy #6
        lda (c_sp),y
        sta ptr1
        iny
        lda (c_sp),y
        sta ptr1+1
        ldy #4
        lda (c_sp),y
        ldy #0
        sec
        sbc (ptr1),y
        sta dx
        ldy #5
        lda (c_sp),y
        ldy #1
        sbc (ptr1),y
        sta dx+1
        ldy #2
        lda (c_sp),y
        sec
        sbc (ptr1),y
        sta dy
        ldy #3
        lda (c_sp),y
        sbc (ptr1),y
        sta dy+1
        ldy #4
        lda (ptr1),y
        ora #128
        cmp key
        beq cached
        sta key
        jsr _rc_sin
        sta sine
        stx sine+1
        lda key
        clc
        adc #32
        jsr _rc_sin
        sta cosine
        stx cosine+1
cached: lda dx
        ldx dx+1
        sta ptr1
        stx ptr1+1
        lda cosine
        ldx cosine+1
        jsr multiply
        jsr save
        lda dy
        ldx dy+1
        sta ptr1
        stx ptr1+1
        lda sine
        ldx sine+1
        jsr multiply
        jsr sum_q8
        lda depth
        ldx depth+1
        jsr store
        lda dy
        ldx dy+1
        sta ptr1
        stx ptr1+1
        lda cosine
        ldx cosine+1
        jsr multiply
        jsr save
        lda dx
        ldx dx+1
        sta ptr1
        stx ptr1+1
        lda sine
        ldx sine+1
        jsr multiply
        jsr negate24
        jsr sum_q8
        lda side
        ldx side+1
        jsr store
        jmp incsp8
save:   lda ptr3
        sta sum
        lda ptr3+1
        sta sum+1
        lda tmp1
        sta sum+2
        rts
store:  sta ptr1
        stx ptr1+1
        lda ptr3+1
        sta (ptr1)
        ldy #1
        lda tmp1
        sta (ptr1),y
        rts
sum_q8: clc
        lda ptr3
        adc sum
        sta ptr3
        lda ptr3+1
        adc sum+1
        sta ptr3+1
        lda tmp1
        adc sum+2
        sta tmp1
        bpl rounded
        lda ptr3
        beq rounded
        inc ptr3+1
        bne rounded
        inc tmp1
rounded:rts
; ptr1 signed delta, AX signed coefficient. Product tmp1:ptr3+1:ptr3.
multiply:
        sta tmp2
        txa
        eor ptr1+1
        and #128
        sta tmp3
        txa
        bpl coeff
        sec
        lda #0
        sbc tmp2
        sta tmp2
        lda #0
        sbc #$FF
        tax
coeff:  lda ptr1+1
        bpl magnitude
        sec
        lda #0
        sbc ptr1
        sta ptr1
        lda #0
        sbc ptr1+1
        sta ptr1+1
magnitude:
        stz ptr3
        cpx #0
        beq small
        lda ptr1
        sta ptr3+1
        lda ptr1+1
        sta tmp1
        bra signed
small:  stz ptr3+1
        stz tmp1
        ldx #8
bitloop:asl ptr3
        rol ptr3+1
        rol tmp1
        asl tmp2
        bcc advance
        clc
        lda ptr3
        adc ptr1
        sta ptr3
        lda ptr3+1
        adc ptr1+1
        sta ptr3+1
        bcc advance
        inc tmp1
advance:dex
        bne bitloop
signed: lda tmp3
        beq rounded
negate24:
        sec
        lda #0
        sbc ptr3
        sta ptr3
        lda #0
        sbc ptr3+1
        sta ptr3+1
        lda #0
        sbc tmp1
        sta tmp1
        rts
.endproc

.ifdef RC_SINE_NATIVE
; Exact samples of model.c's interpolated quarter wave. Keep the 256 peak
; separate, so all other samples fit in bytes. No BSS or approximation.
.export _rc_sin
.import negax
.segment "RODATA"
sine_quarter: .byte 0,12,25,37,50,62,74,86,98,109,121,131,142,152,162,171,181,189,198,205,213,219,226,231,237,241,245,248,251,253,255,255
.segment "CODE"
.proc _rc_sin
        asl a
        php
        lsr a
        and #63
        cmp #33
        bcc folded
        eor #$FF
        clc
        adc #65
folded: cmp #32
        beq peak
        tax
        lda sine_quarter,x
        ldx #0
        bra sign
peak:   lda #0
        ldx #1
sign:   plp
        bpl positive
        jmp negax
positive:
        rts
.endproc
.endif

.ifdef RC_PAGE_COLUMN_6502
; Linker aligns this dedicated, loader-owned mutable segment before BSS.
; Newly recovered engine space pays the padding; no frontend or ABI change.
.export _rc_column_buffer
.segment "RC_COLUMN"
_rc_column_buffer: .res 144
.endif
