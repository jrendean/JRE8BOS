; Private C fastcall RAM-column leaf, record in AX. No IO or callbacks.
; Scratch ZP is caller-clobbered; regbank untouched. 144 rows, even slots in 40R.
.export _rc_wall_build
.import _rc_column_half,rc_fill_even_6502
.importzp ptr1,ptr2,ptr3,ptr4,sreg,tmp1,tmp2,tmp3,tmp4
.ifdef RC_WALL_PLANS
.import _rc_wall_plan
.ifdef RC_PACKED_JOINTS
.import _rc_joint_masks
.else
.import _rc_joint_rows
.endif
.endif
.segment "CODE"
.ifdef RC_WALL_CACHE_NATIVE
.export _rc_wall_cached_build
.import _rc_wall_cache_key,_rc_foreground_written
; AX=work. Keep the unconditional leaf separate; no pointer survives a call.
.proc _rc_wall_cached_build
        sta ptr1
        stx ptr1+1
        lda _rc_foreground_written
        bne miss
        ldy #2
compare:
        lda (ptr1),y
        cmp _rc_wall_cache_key,y
        bne miss
        dey
        bpl compare
        rts
miss:   ldy #2
copy:   lda (ptr1),y
        sta _rc_wall_cache_key,y
        dey
        bpl copy
        jmp ::_rc_wall_build::unpack
.endproc
.endif
.proc _rc_wall_build
        sta ptr1
        stx ptr1+1
unpack:
        ldy #3
        lda (ptr1),y
        sta ptr2
        iny
        lda (ptr1),y
        sta ptr2+1
        ldy #0
        lda (ptr1),y
        sta tmp1
        iny
        lda (ptr1),y
        sta tmp2
        iny
        lda (ptr1),y
        beq rib
        cmp #8
        bne flat
rib:    dec tmp2
flat:   lda tmp2
        asl a
        asl a
        asl a
        asl a
        ora tmp2
        sta tmp3
        ldy #1
        lda (ptr1),y
        cmp #5
        bcc seam
        sec
        sbc #2
seam:   sta tmp2
        asl a
        asl a
        asl a
        asl a
        ora tmp2
        sta tmp4
        lda #144
        sec
        sbc tmp1
        lsr a
        sta sreg
        tax
        ldy #0
        lda #$22
        jsr fill
        ldx tmp1
        lda tmp3
        jsr fill
        tya
        eor #$FF
        clc
        adc #145
        tax
        lda #$33
        jsr fill
joints:
.ifdef RC_WALL_PLANS
        lda _rc_wall_plan
        bne active
        jmp original
active: lda tmp1
.ifdef RC_PACKED_JOINTS
        cmp #17
        bcc finished
        ldx _rc_column_half
        bne half
        cmp #24
        bcc sill            ; small heights retain the sparse joint loop
        and #7
        tax
        lda _rc_joint_masks,x
        sta ptr3
        lda tmp1
        lsr a
        lsr a
        lsr a
        sta ptr4
        ldy sreg
        lda tmp4
        sta (ptr2),y
        .repeat 7
        asl ptr3
        tya
        adc ptr4
        tay
        lda tmp4
        sta (ptr2),y
        .endrepeat
sill:
.else
        sec
        sbc #17
        bcc finished
        tax
        lda tmp4
        .repeat 8, band
        ldy _rc_joint_rows+128*band,x
        sta (ptr2),y
        .endrepeat
.endif
        ; A dark sill outlines the floor contact on near walls.
        lda sreg
        clc
        adc tmp1
        tay
        dey
        lda #$11
        sta (ptr2),y
.ifdef RC_PACKED_JOINTS
        lda tmp1
        cmp #24
        bcc original
.endif
finished:
        rts
.ifdef RC_PACKED_JOINTS
half:   ; The normal sparse path writes only even rows. Match the sill
        ; when visible and never touch a skipped byte.
        clc
        adc sreg
        dec a
        lsr a
        bcs original
        asl a
        tay
        lda #$11
        sta (ptr2),y
.endif
original:
.endif
        lda tmp1
        and #7
        sta ptr3
        stz ptr3+1
        lda tmp1
        lsr a
        lsr a
        lsr a
        sta sreg+1
        ldy sreg
        ldx #8
joint:  lda sreg+1
        sta ptr4
        clc
        lda ptr3+1
        adc ptr3
        cmp #8
        bcc remainder
        sbc #8
        inc ptr4
remainder:
        sta ptr3+1
        lda ptr4
        cmp #3
        bcc advance
        lda _rc_column_half
        beq drawjoint
        tya
        lsr a
        bcs advance
drawjoint:
        lda tmp4
        sta (ptr2),y
advance:
        tya
        clc
        adc ptr4
        tay
        dex
        bne joint
        rts
; Fill X bytes, Y output offset. Four stores share one loop branch.
fill:   cpx #0
        beq empty
        pha
        lda _rc_column_half
        bne halffill
        pla
        pha
        txa
        and #3
        sta ptr4
        txa
        lsr a
        lsr a
        tax
        lda ptr4
        beq groupsonly
        pla
head:   sta (ptr2),y
        iny
        dec ptr4
        bne head
        bra groups
groupsonly:
        pla
groups: cpx #0
        beq empty
group:  .repeat 4
        sta (ptr2),y
        iny
        .endrepeat
        dex
        bne group
empty:  rts
halffill:
        pla
        jmp rc_fill_even_6502
.endproc
