; C fastcall pointer in A/X. Leaf, nonreentrant; no callbacks or mapper changes.
; Work-record layout is checked by dda.h. cc65 scratch ZP is caller-clobbered;
; regbank is not touched. All arithmetic is unsigned 16-bit, with 32 steps max.
.export _rc_dda_walk
.importzp ptr1,ptr2,ptr3,ptr4,sreg,tmp1,tmp2,tmp3,tmp4
.segment "BSS"
delta_x: .res 2
delta_y: .res 2
side: .res 1
.segment "CODE"
.proc _rc_dda_walk
        sta ptr1
        stx ptr1+1
        ldy #0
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
        sta delta_x
        iny
        lda (ptr1),y
        sta delta_x+1
        iny
        lda (ptr1),y
        sta delta_y
        iny
        lda (ptr1),y
        sta delta_y+1
        iny
        lda (ptr1),y
        sta tmp1
        iny
        lda (ptr1),y
        sta tmp2
        iny
        lda (ptr1),y
        sta tmp3
        iny
        lda (ptr1),y
        sta tmp4
        ldy #16
        lda (ptr1),y
        sta ptr2
        iny
        lda (ptr1),y
        sta ptr2+1
        ldx #32
walk:   lda ptr3+1
        cmp ptr4+1
        bcc cross_x
        bne cross_y
        lda ptr3
        cmp ptr4
        bcs cross_y
cross_x:
        lda ptr3
        sta sreg
        lda ptr3+1
        sta sreg+1
        clc
        lda ptr3
        adc delta_x
        sta ptr3
        lda ptr3+1
        adc delta_x+1
        sta ptr3+1
        clc
        lda tmp1
        adc tmp3
        sta tmp1
        stz side
        bra bounds
cross_y:
        lda ptr4
        sta sreg
        lda ptr4+1
        sta sreg+1
        clc
        lda ptr4
        adc delta_y
        sta ptr4
        lda ptr4+1
        adc delta_y+1
        sta ptr4+1
        clc
        lda tmp2
        adc tmp4
        sta tmp2
        lda #1
        sta side
bounds: lda tmp1
        cmp #16
        bcs outside
        lda tmp2
        cmp #16
        bcs outside
        asl a
        asl a
        asl a
        asl a
        ora tmp1
        tay
        lda (ptr2),y
        bne finish
        dex
        beq finish
        jmp walk
outside:
        lda #1
finish: ldy #15
        sta (ptr1),y
        dey
        lda side
        sta (ptr1),y
        dey
        lda sreg+1
        sta (ptr1),y
        dey
        lda sreg
        sta (ptr1),y
        ldy #9
        lda tmp2
        sta (ptr1),y
        dey
        lda tmp1
        sta (ptr1),y
        ldy #3
        lda ptr4+1
        sta (ptr1),y
        dey
        lda ptr4
        sta (ptr1),y
        dey
        lda ptr3+1
        sta (ptr1),y
        dey
        lda ptr3
        sta (ptr1),y
        rts
.endproc
