; Private C fastcall rc_ray(player*,column,hit*), hit AX; 3 argument bytes.
; Exact camera-plane Q8 products (magnitude<=256, camera<=158). The compact
; eight-bit high-product avoids generic C stack/multiply/sign adapters.
; Angle-only reciprocal cache; no position/map/result caching. No callbacks.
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
.macro ray_angle_update done
        .local clear
        ldy #4
        lda (ptr1),y
        ora #128
        cmp ray_key
        beq done
        sta ray_key
        jsr _rc_ray_sine_source
        sta ray_sin
        stx ray_sin+1
        jsr ::ray_magnitude
        sta ray_ay
        stx ray_ay+1
        lda ray_key
        clc
        adc #32
        jsr _rc_ray_sine_source
        sta ray_cos
        stx ray_cos+1
        jsr ::ray_magnitude
        sta ray_ax
        stx ray_ax+1
        lda #0
.ifdef RC_RAY_VALID_CLEAR_6502
        ; Only tx owns validity. A miss rewrites both reciprocal terms before
        ; either is read. Two forty-entry halves keep indexed offsets in Y.
        ldy #0
clear:  sta ray_terms,y
        sta ray_terms+160,y
        iny
        sta ray_terms,y
        sta ray_terms+160,y
        iny
        iny
        iny
        cpy #160
        bne clear
.else
        ldy #160
clear:  dey
        sta ray_terms,y
        sta ray_terms+160,y
        bne clear
.endif
.endmacro
.ifdef RC_FRAME_RAYS_6502
.export _rc_ray_begin,_rc_ray_ready
.proc _rc_ray_begin
        sta ptr1
        stx ptr1+1
        ray_angle_update ready
ready:  rts
.endproc
.ifndef RC_ENGINE_CLIENT
.export _rc_ray
; Ordinary API retained for fixtures/independent callers; the shipping
; renderer selects its stable angle once and calls the ready entry instead.
.proc _rc_ray
        pha
        phx
        ldy #1
        lda (c_sp),y
        pha
        iny
        lda (c_sp),y
        tax
        pla
        jsr _rc_ray_begin
        plx
        pla
        jmp _rc_ray_ready
.endproc
.endif
.proc _rc_ray_ready
.else
.export _rc_ray
.proc _rc_ray
.endif
        pha
        phx
        ldy #0
        lda (c_sp),y
        sta ray_column
.ifndef RC_FRAME_RAYS_6502
        iny
        lda (c_sp),y
        sta ptr1
        iny
        lda (c_sp),y
        sta ptr1+1
        ray_angle_update cached
.endif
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
; Return high byte of AX*camera in A, X=0. AX is unsigned 0..256.
high_product:
        dex
        bne small
        lda ray_camera
        rts
small:
.ifdef RC_RAY_ZERO_6502
        tax
        beq product_done
.endif
        sta tmp1
        lda ray_camera
        sta tmp2
        lda #0
.ifdef RC_RAY_PRODUCT_PAIR_6502
        ldx #4
.else
        ldx #8
.endif
bitloop:lsr tmp2
        bcc noadd
        clc
        adc tmp1
noadd:  ror a
.ifdef RC_RAY_PRODUCT_PAIR_6502
        lsr tmp2
        bcc noadd_pair
        clc
        adc tmp1
noadd_pair:
        ror a
.endif
        dex
        bne bitloop
product_done:
        rts
.endproc
.export ray_camera,rc_ray_product_6502
.ifdef RC_FRAME_RAYS_6502
rc_ray_product_6502 = _rc_ray_ready::high_product
.else
rc_ray_product_6502 = _rc_ray::high_product
.endif

ray_magnitude:
        cpx #$80
        bcc positive
        jmp negax
positive:rts
