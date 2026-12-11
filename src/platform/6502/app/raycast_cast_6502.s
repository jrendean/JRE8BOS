; Fused C fastcall rc_cast(p,dx,dy,hit*): hit AX, dy/dx/p on c_sp.
; One callback-free scope owns setup, 32-step DDA and raw-t texture arithmetic.
; Exact unsigned math; private BSS, caller scratch ZP, regbank untouched.
.export _rc_cast
.export _rc_cast_step
_rc_cast_step = _rc_cast::walk
.import _rc_cast_map_source,_rc_reciprocal,_rc_ray_cached,incsp6
.importzp c_sp,ptr1,ptr2,ptr3,ptr4,sreg,tmp1,tmp2,tmp3,tmp4
.macpack longbranch
.segment "BSS"
hit: .res 2
px: .res 2
py: .res 2
dx: .res 2
dy: .res 2
ax: .res 2
ay: .res 2
tx: .res 2
ty: .res 2
sx: .res 2
sy: .res 2
mx: .res 1
my: .res 1
stepx: .res 1
stepy: .res 1
distance: .res 2
side: .res 1
material: .res 1
map: .res 2
count: .res 1
.segment "CODE"
.proc _rc_cast
        sta hit
        stx hit+1
        ldy #0
        lda (c_sp),y
        sta dy
        iny
        lda (c_sp),y
        sta dy+1
        iny
        lda (c_sp),y
        sta dx
        iny
        lda (c_sp),y
        sta dx+1
        iny
        lda (c_sp),y
        sta ptr1
        iny
        lda (c_sp),y
        sta ptr1+1
        ldy #0
        lda (ptr1),y
        sta px
        iny
        lda (ptr1),y
        sta px+1
        sta mx
        iny
        lda (ptr1),y
        sta py
        iny
        lda (ptr1),y
        sta py+1
        sta my
        jsr _rc_cast_map_source
        sta map
        stx map+1
        lda dx
        ldx dx+1
        jsr absolute
        sta ax
        stx ax+1
        lda dy
        ldx dy+1
        jsr absolute
        sta ay
        stx ay+1
        ora ax
        ora ax+1
        ora ay+1
        jeq zero
        lda _rc_ray_cached
        sta ptr1
        lda _rc_ray_cached+1
        sta ptr1+1
        ora ptr1
        beq divide
        ldy #0
        lda (ptr1),y
        iny
        ora (ptr1),y
        beq divide
        dey
        lda (ptr1),y
        sta tx
        iny
        lda (ptr1),y
        sta tx+1
        iny
        lda (ptr1),y
        sta ty
        iny
        lda (ptr1),y
        sta ty+1
        bra setup
divide: lda ax
        ldx ax+1
        jsr reciprocal
        sta tx
        stx tx+1
        lda ay
        ldx ay+1
        jsr reciprocal
        sta ty
        stx ty+1
        lda _rc_ray_cached
        sta ptr1
        lda _rc_ray_cached+1
        sta ptr1+1
        ora ptr1
        beq setup
        ldy #0
        lda tx
        sta (ptr1),y
        iny
        lda tx+1
        sta (ptr1),y
        iny
        lda ty
        sta (ptr1),y
        iny
        lda ty+1
        sta (ptr1),y
setup:  lda #1
        sta stepx
        sta stepy
        lda ax
        ora ax+1
        beq xinfinity
        lda tx
        sta ptr1
        lda tx+1
        sta ptr1+1
        lda dx+1
        bmi xnegative
        lda px
        beq xfull
        eor #$FF
        inc a
        bra xfrac
xnegative:
        dec stepx
        dec stepx
        lda px
xfrac:  jsr fraction
        bra xready
xfull:  lda tx
        ldx tx+1
        bra xready
xinfinity:
        lda #$FF
        ldx #$7F
xready: sta sx
        stx sx+1
        lda ay
        ora ay+1
        beq yinfinity
        lda ty
        sta ptr1
        lda ty+1
        sta ptr1+1
        lda dy+1
        bmi ynegative
        lda py
        beq yfull
        eor #$FF
        inc a
        bra yfrac
ynegative:
        dec stepy
        dec stepy
        lda py
yfrac:  jsr fraction
        bra yready
yfull:  lda ty
        ldx ty+1
        bra yready
yinfinity:
        lda #$FF
        ldx #$7F
yready: sta sy
        stx sy+1
        lda map
        sta ptr2
        lda map+1
        sta ptr2+1
        lda #32
        sta count
walk:   lda sx+1
        cmp sy+1
        bcc crossx
        bne crossy
        lda sx
        cmp sy
        bcs crossy
crossx: lda sx
        sta distance
        lda sx+1
        sta distance+1
        clc
        lda sx
        adc tx
        sta sx
        lda sx+1
        adc tx+1
        sta sx+1
        clc
        lda mx
        adc stepx
        sta mx
        stz side
        bra cell
crossy: lda sy
        sta distance
        lda sy+1
        sta distance+1
        clc
        lda sy
        adc ty
        sta sy
        lda sy+1
        adc ty+1
        sta sy+1
        clc
        lda my
        adc stepy
        sta my
        lda #1
        sta side
cell:   lda mx
        cmp #16
        bcs outside
        lda my
        cmp #16
        bcs outside
        asl a
        asl a
        asl a
        asl a
        ora mx
        tay
        lda (ptr2),y
        bne found
        dec count
        jne walk
        bra found
outside:lda #1
found:  sta material
        lda distance
        sta ptr1
        lda distance+1
        sta ptr1+1
        lda side
        beq texy
        lda ax
        sta ptr3
        lda ax+1
        sta ptr3+1
        jsr product_low
        lda dx+1
        bpl xadd
        lda tmp2
        eor #$FF
        inc a
        sta tmp2
xadd:   lda px
        bra texadd
texy:   lda ay
        sta ptr3
        lda ay+1
        sta ptr3+1
        jsr product_low
        lda dy+1
        bpl yadd
        lda tmp2
        eor #$FF
        inc a
        sta tmp2
yadd:   lda py
texadd: clc
        adc tmp2
        lsr a
        lsr a
        lsr a
        lsr a
        sta tmp4
        lda distance+1
        bne result
        lda distance
        cmp #16
        bcs result
        lda #16
        sta distance
result: lda hit
        sta ptr1
        lda hit+1
        sta ptr1+1
        ldy #0
        lda distance
        sta (ptr1),y
        iny
        lda distance+1
        sta (ptr1),y
        iny
        lda material
        sta (ptr1),y
        iny
        lda side
        sta (ptr1),y
        iny
        lda tmp4
        sta (ptr1),y
        jmp incsp6
zero:   lda #$FF
        sta distance
        lda #$7F
        sta distance+1
        lda #1
        sta material
        stz side
        stz tmp4
        bra result
absolute:
        cpx #$80
        bcc positive
        sta tmp1
        stx tmp2
        sec
        lda #0
        sbc tmp1
        pha
        lda #0
        sbc tmp2
        tax
        pla
positive:rts
reciprocal:
        cpx #0
        bne divreal
        cmp #3
        bcs divreal
        lda #$FF
        ldx #$7F
        rts
divreal:jmp _rc_reciprocal
; A=frac 0..255, ptr1=delta16. Return floor(frac*delta/256) AX.
fraction:
.ifdef RC_FRACTION_FAST_6502
        tax
        beq fraczero
        cmp #128
        bne fracgeneral
        lda ptr1+1
        lsr a
        tax
        lda ptr1
        ror a
        rts
fraczero:
        rts
fracgeneral:
.endif
        sta tmp4
        stz tmp1
        stz tmp2
        stz tmp3
        ldx #8
fracbit:asl tmp1
        rol tmp2
        rol tmp3
        asl tmp4
        bcc fracnext
        clc
        lda tmp1
        adc ptr1
        sta tmp1
        lda tmp2
        adc ptr1+1
        sta tmp2
        bcc fracnext
        inc tmp3
fracnext:
        dex
        bne fracbit
        lda tmp2
        ldx tmp3
        rts
; Low product ptr1*ptr3 -> tmp2:tmp1. Texture only needs tmp2.
product_low:
        stz tmp1
        stz tmp2
        lda ptr3
        ora ptr3+1
        beq muldone
mulbit: lsr ptr3+1
        ror ptr3
        bcc mulnext
        clc
        lda tmp1
        adc ptr1
        sta tmp1
        lda tmp2
        adc ptr1+1
        sta tmp2
mulnext:asl ptr1
        rol ptr1+1
        lda ptr3
        ora ptr3+1
        bne mulbit
muldone:
        rts
.endproc
.export rc_fraction_6502
rc_fraction_6502 = _rc_cast::fraction
