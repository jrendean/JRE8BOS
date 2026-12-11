; Private fastcall RAM compositor, AX=foreground.h work record.
; Input records, regbank and IO untouched. Caller scratch ZP only.
; Geometry is clipped/precomputed once per actor, not once per column.
.export _rc_foreground_build
.import _rc_column_half,rc_fill_even_6502
.ifdef RC_WALL_CACHE
.import _rc_foreground_written
.endif

.importzp ptr1,ptr2,ptr3,ptr4,sreg,tmp1,tmp2,tmp3,tmp4
.macpack longbranch
.segment "CODE"
.proc _rc_foreground_build
.ifdef RC_WALL_CACHE
        stz _rc_foreground_written
.endif
        sta ptr1
        stx ptr1+1
        ldy #0
        lda (ptr1),y
        sta ptr2
        iny
        lda (ptr1),y
        sta ptr2+1
        iny
        lda (ptr1),y
        sta ptr3
        iny
        lda (ptr1),y
        sta ptr3+1
        iny
        lda (ptr1),y
        sta ptr4
        iny
        lda (ptr1),y
        sta ptr4+1
        iny
        lda (ptr1),y
        sta sreg
        iny
        lda (ptr1),y
        sta sreg+1
        iny
        lda (ptr1),y
        sta tmp1
        iny
        lda (ptr1),y
        sta tmp2
        iny
        lda (ptr1),y
        sta tmp3
next:   lda tmp2
        jeq weapon
        dec tmp2
        lda (ptr4)
        inc ptr4
        bne index
        inc ptr4+1
index:  sta tmp4
        asl a
        clc
        adc tmp4
        asl a
        asl a
        clc
        adc tmp4
        clc
        adc ptr3
        sta ptr1
        lda ptr3+1
        adc #0
        sta ptr1+1
        ldy #3
        lda tmp1
        cmp (ptr1),y
        jcc next
        iny
        cmp (ptr1),y
        beq bounds
        jcs next
bounds: ldy #0
        lda (ptr1),y
        cmp sreg
        iny
        lda (ptr1),y
        sbc sreg+1
        jcs next
        ldy #2
        lda tmp1
        sec
        sbc (ptr1),y
        bpl relative
        eor #$FF
        inc a
relative:
        sta tmp4
        ldy #8
        lda (ptr1),y
        cmp #1
        jeq key
        cmp #2
        jeq medkit
        ldy #10
        lda (ptr1),y
        lsr a
        lsr a
        inc a
        cmp tmp4
        jcc arms
        jeq arms
        ldy #9
        lda (ptr1),y
        tax
        ldy #5
        lda (ptr1),y
        tay
        lda #$CC
        jsr fill
        ldy #10
        lda (ptr1),y
        dey
        sec
        sbc (ptr1),y
        tax
        lda (ptr1),y
        ldy #5
        clc
        adc (ptr1),y
        tay
        lda tmp4
        beq eye
        lda #$FF
        bra eyespan
eye:    lda #$CC
eyespan:jsr fill
        ldy #11
        lda (ptr1),y
        tax
        dey
        lda (ptr1),y
        ldy #5
        clc
        adc (ptr1),y
        tay
        phy
        ldy #7
        lda (ptr1),y
        ply
        jsr fill
        lda tmp4
        jeq next
        ldy #9
        lda (ptr1),y
        tax
        ldy #12
        lda (ptr1),y
        tay
        lda #$DD
        jsr fill
        jmp next
arms:   ldy #10
        lda (ptr1),y
        tax
        ldy #5
        clc
        adc (ptr1),y
        tay
        phy
        ldy #7
        lda (ptr1),y
        ply
        jsr fill
        jmp next
medkit: ldy #6
        lda (ptr1),y
        tax
        dey
        lda (ptr1),y
        tay
        lda #$CC
        jsr fill
        lda tmp4
        beq whole
        ldy #10
        lda (ptr1),y
        tax
        ldy #5
        clc
        adc (ptr1),y
        tay
        lda #$FF
        jsr fill
        jmp next
whole:  ldy #6
        lda (ptr1),y
        tax
        dey
        lda (ptr1),y
        tay
        lda #$FF
        jsr fill
        jmp next
key:    ldy #10
        lda (ptr1),y
        lsr a
        lsr a
        inc a
        cmp tmp4
        bcc keyside
        beq keyside
        lda (ptr1),y
        tax
        ldy #5
        lda (ptr1),y
        tay
        lda #$EE
        jsr fill
keyside:ldy #2
        lda (ptr1),y
        bmi keybar
        cmp tmp1
        bcs keystem
keybar: ldy #9
        lda (ptr1),y
        tax
        iny
        lda (ptr1),y
        ldy #5
        clc
        adc (ptr1),y
        tay
        lda #$EE
        jsr fill
keystem:lda tmp4
        jne next
        ldy #6
        lda (ptr1),y
        tax
        dey
        lda (ptr1),y
        tay
        lda #$EE
        jsr fill
        jmp next
weapon: lda tmp1
        sec
        sbc #35
        cmp #10
        bcs barrel
        cmp #0
        beq border
        cmp #9
        beq border
        lda #$55
        bra grip
border: lda #$44
grip:   ldy #126
        ldx #18
        jsr fill
barrel: lda tmp1
        sec
        sbc #38
        cmp #4
        bcs flash
        cmp #0
        beq edge
        cmp #3
        beq edge
        lda #$44
        bra muzzle
edge:   lda #$66
muzzle: ldy #114
        ldx #30
        jsr fill
flash:  lda tmp3
        beq cross
        lda tmp1
        sec
        sbc #37
        cmp #6
        bcs cross
        lda tmp1
        and #1
        beq bright
        lda #$BB
        bra flare
bright: lda #$FF
flare:  ldy #103
        ldx #11
        jsr fill
cross:  lda tmp1
        cmp #39
        bne dot
        ldy #70
        ldx #5
        lda #$FF
        jsr fill
dot:    lda tmp1
        cmp #40
        bne done
        ldy #72
        lda #$FF
        sta (ptr2),y
.ifdef RC_WALL_CACHE
        inc _rc_foreground_written
.endif
done:   rts
fill:   cpx #0
        beq empty
.ifdef RC_WALL_CACHE
        inc _rc_foreground_written
.endif
        pha
        lda _rc_column_half
        bne half
        pla
span:   sta (ptr2),y
        iny
        dex
        bne span
empty:  rts
half:   pla
        jmp rc_fill_even_6502
.endproc
