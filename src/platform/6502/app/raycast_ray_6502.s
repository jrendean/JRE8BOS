; Private C fastcall rc_ray(player*,column,hit*), hit AX; 3 argument bytes.
; Exact camera-plane Q8 products (magnitude<=256, camera<=158). The compact
; eight-bit high-product avoids generic C stack/multiply/sign adapters.
; Angle-only reciprocal cache; no position/map/result caching. No callbacks.
.export _rc_ray
.import _rc_cast,_rc_ray_sine_source,_rc_ray_cached,pushax,incsp3,negax
.importzp c_sp,ptr1,tmp1,tmp2
.segment "BSS"
ray_column: .res 1
ray_key: .res 1
ray_cos: .res 2
ray_sin: .res 2
ray_ax: .res 2
ray_ay: .res 2
ray_left: .res 1
ray_camera: .res 1
ray_terms: .res 320
.segment "CODE"
.proc _rc_ray
        pha
        phx
        ldy #0
        lda (c_sp),y
        sta ray_column
        iny
        lda (c_sp),y
        sta ptr1
        iny
        lda (c_sp),y
        sta ptr1+1
        ldy #4
        lda (ptr1),y
        ora #128
        cmp ray_key
        beq cached
        sta ray_key
        jsr _rc_ray_sine_source
        sta ray_sin
        stx ray_sin+1
        jsr magnitude
        sta ray_ay
        stx ray_ay+1
        lda ray_key
        clc
        adc #32
        jsr _rc_ray_sine_source
        sta ray_cos
        stx ray_cos+1
        jsr magnitude
        sta ray_ax
        stx ray_ax+1
        lda #0
        ldy #160
clear:  dey
        sta ray_terms,y
        sta ray_terms+160,y
        bne clear
cached: lda ray_column
        asl a
        asl a
        ldx #0
        bcc pointer
        inx
pointer:clc
        adc #<ray_terms
        sta _rc_ray_cached
        txa
        adc #>ray_terms
        sta _rc_ray_cached+1
        stz ray_left
        lda ray_column
        cmp #40
        bcs right
        lda #128
        sta ray_left
        lda ray_column
        asl a
        asl a
        eor #$FF
        clc
        adc #159
        bra camera
right:  asl a
        asl a
        sec
        sbc #158
camera: sta ray_camera
        ldy #1
        lda (c_sp),y
        pha
        iny
        lda (c_sp),y
        tax
        pla
        jsr pushax
        lda ray_ay
        ldx ray_ay+1
        jsr high_product
        sta tmp1
        lda ray_sin+1
        eor ray_left
        bpl xpositive
        lda tmp1
        jsr negax
        bra xoffset
xpositive:
        lda tmp1
xoffset:sta tmp1
        stx tmp2
        sec
        lda ray_cos
        sbc tmp1
        pha
        lda ray_cos+1
        sbc tmp2
        tax
        pla
        jsr pushax
        lda ray_ax
        ldx ray_ax+1
        jsr high_product
        sta tmp1
        lda ray_cos+1
        eor ray_left
        bpl ypositive
        lda tmp1
        jsr negax
        bra yoffset
ypositive:
        lda tmp1
yoffset:sta tmp1
        stx tmp2
        clc
        lda ray_sin
        adc tmp1
        pha
        lda ray_sin+1
        adc tmp2
        tax
        pla
        jsr pushax
        plx
        pla
        jsr _rc_cast
        stz _rc_ray_cached
        stz _rc_ray_cached+1
        jmp incsp3
magnitude:
        cpx #$80
        bcc positive
        jmp negax
positive:rts
; Return high byte of AX*camera in A, X=0. AX is unsigned 0..256.
high_product:
        dex
        bne small
        lda ray_camera
        rts
small:  sta tmp1
        lda ray_camera
        sta tmp2
        lda #0
        ldx #8
bitloop:lsr tmp2
        bcc noadd
        clc
        adc tmp1
noadd:  ror a
        dex
        bne bitloop
        rts
.endproc
