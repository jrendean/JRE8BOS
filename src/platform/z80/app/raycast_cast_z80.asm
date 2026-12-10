; Fused C-callable rc_cast(p,dx,dy,hit), ordinary zsdcc stack ABI.
; Full setup/grid walk/texture in one scope; no work-record adapter.
; Original integer DDA, exact reciprocal via the selected C/library adapter.
; Signed texture uses RAW, unclamped t.
; Nonreentrant, preserves IX/IY. No IO/input callbacks. Map is always live.
PUBLIC _rc_cast
PUBLIC _rc_cast_step
PUBLIC rc_fraction_z80
PUBLIC rc_product_z80
EXTERN _rc_cast_map_source, _rc_reciprocal
EXTERN _rc_ray_cached
SECTION bss_compiler
cast_px: defs 2
cast_py: defs 2
cast_dx: defs 2
cast_dy: defs 2
cast_ax: defs 2
cast_ay: defs 2
cast_tx: defs 2
cast_ty: defs 2
cast_sx: defs 2
cast_sy: defs 2
cast_mx: defs 1
cast_my: defs 1
cast_stepx: defs 1
cast_stepy: defs 1
cast_t: defs 2
cast_side: defs 1
cast_material: defs 1
cast_hit: defs 2
cast_count: defs 1
IFDEF RC_CAST_LOCAL
cast_map: defs 2
ENDIF
SECTION code_compiler
_rc_cast:
IFNDEF RC_CAST_ARGS_STREAM
        push ix
        ld ix,0
        add ix,sp
ENDIF
IFNDEF RC_CAST_LOCAL
        push iy
ENDIF
        call _rc_cast_map_source
IFDEF RC_CAST_LOCAL
        ld (cast_map),hl
ELSE
        push hl
        pop iy
ENDIF
IFDEF RC_CAST_ARGS_STREAM
        ; Read the ordinary four-word argument block sequentially. This path
        ; requires local map storage, so IX/IY never need to be touched. Keep
        ; the dx slot on our own stack while copying live player coordinates.
cast_args_stream:
        ld hl,2
        add hl,sp
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        push hl
        ex de,hl
ELSE
        ld l,(ix+4)
        ld h,(ix+5)
ENDIF
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld (cast_px),de
        ld a,d
        ld (cast_mx),a
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld (cast_py),de
        ld a,d
        ld (cast_my),a
IFDEF RC_CAST_ARGS_STREAM
        pop hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld (cast_dx),de
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld (cast_dy),de
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld (cast_hit),de
        ld hl,(cast_dx)
        call absolute
        ld (cast_ax),hl
        ld hl,(cast_dy)
ELSE
        ld l,(ix+10)
        ld h,(ix+11)
        ld (cast_hit),hl
        ld l,(ix+6)
        ld h,(ix+7)
        ld (cast_dx),hl
        call absolute
        ld (cast_ax),hl
        ld l,(ix+8)
        ld h,(ix+9)
        ld (cast_dy),hl
ENDIF
        call absolute
        ld (cast_ay),hl
        ld de,(cast_ax)
        ld a,h
        or l
        or d
        or e
        jp z,zero
        ld hl,(_rc_ray_cached)
        ld a,h
        or l
        jr z,divide
        ld e,(hl)
        inc hl
        ld d,(hl)
        dec hl
        ld a,d
        or e
        jr z,divide
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld (cast_tx),de
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld (cast_ty),de
        jr setup
divide: ld hl,(cast_ax)
        call reciprocal
        ld (cast_tx),hl
        ld hl,(cast_ay)
        call reciprocal
        ld (cast_ty),hl
        ld hl,(_rc_ray_cached)
        ld a,h
        or l
        jr z,setup
        ld de,(cast_tx)
        ld (hl),e
        inc hl
        ld (hl),d
        inc hl
        ld de,(cast_ty)
        ld (hl),e
        inc hl
        ld (hl),d
setup:  ld de,(cast_tx)
        ld hl,(cast_ax)
        ld a,h
        or l
        ld hl,32767
        ld b,1
        jr z,sxready
        ld a,(cast_dx+1)
        bit 7,a
        ld a,(cast_px)
        jr z,xpositive
        ld b,$FF
        jr xfraction
xpositive:
        neg
        jr nz,xfraction
        ex de,hl
        jr sxready
xfraction:
        push bc
        call fraction
        pop bc
sxready:
        ld (cast_sx),hl
        ld a,b
        ld (cast_stepx),a
        ld de,(cast_ty)
        ld hl,(cast_ay)
        ld a,h
        or l
        ld hl,32767
        ld b,1
        jr z,syready
        ld a,(cast_dy+1)
        bit 7,a
        ld a,(cast_py)
        jr z,ypositive
        ld b,$FF
        jr yfraction
ypositive:
        neg
        jr nz,yfraction
        ex de,hl
        jr syready
yfraction:
        push bc
        call fraction
        pop bc
syready:
        ld (cast_sy),hl
        ld a,b
        ld (cast_stepy),a
        ld a,32
        ld (cast_count),a
_rc_cast_step:
walk:   ld hl,(cast_sx)
        ld de,(cast_sy)
        or a
        sbc hl,de
        jr nc,ystep
IFDEF RC_CAST_LOCAL
        add hl,de
ELSE
        ld hl,(cast_sx)
ENDIF
        ld (cast_t),hl
        ld de,(cast_tx)
        add hl,de
        ld (cast_sx),hl
        ld a,(cast_stepx)
        ld b,a
        ld a,(cast_mx)
        add a,b
        ld (cast_mx),a
        xor a
        ld (cast_side),a
        jr cell
ystep:
IFDEF RC_CAST_LOCAL
        ex de,hl
ELSE
        ld hl,(cast_sy)
ENDIF
        ld (cast_t),hl
        ld de,(cast_ty)
        add hl,de
        ld (cast_sy),hl
        ld a,(cast_stepy)
        ld b,a
        ld a,(cast_my)
        add a,b
        ld (cast_my),a
        ld a,1
        ld (cast_side),a
cell:   ld a,(cast_my)
        cp 16
        jr nc,outside
        add a,a
        add a,a
        add a,a
        add a,a
        ld b,a
        ld a,(cast_mx)
        cp 16
        jr nc,outside
        or b
        ld e,a
        ld d,0
IFDEF RC_CAST_LOCAL
        ld hl,(cast_map)
ELSE
        push iy
        pop hl
ENDIF
        add hl,de
        ld a,(hl)
        ld (cast_material),a
        or a
        jr nz,texture
        ld a,(cast_count)
        dec a
        ld (cast_count),a
        jp nz,walk
        jr texture
outside:
        ld a,1
        ld (cast_material),a
texture:
        ld a,(cast_side)
        or a
        jr z,tex_y
        ld bc,(cast_ax)
        ld de,(cast_t)
        call product_low
        ld a,(cast_dx+1)
        bit 7,a
        ld a,h
        jr z,xadd
        neg
xadd:   ld b,a
        ld a,(cast_px)
        jr tex_add
tex_y:  ld bc,(cast_ay)
        ld de,(cast_t)
        call product_low
        ld a,(cast_dy+1)
        bit 7,a
        ld a,h
        jr z,yadd
        neg
yadd:   ld b,a
        ld a,(cast_py)
tex_add:
        add a,b
        srl a
        srl a
        srl a
        srl a
        ld c,a
        ld hl,(cast_t)
        ld a,h
        or a
        jr nz,result
        ld a,l
        cp 16
        jr nc,result
        ld l,16
result: ld de,(cast_hit)
        ex de,hl
        ld (hl),e
        inc hl
        ld (hl),d
        inc hl
        ld a,(cast_material)
        ld (hl),a
        inc hl
        ld a,(cast_side)
        ld (hl),a
        inc hl
        ld (hl),c
IFNDEF RC_CAST_LOCAL
        pop iy
ENDIF
IFNDEF RC_CAST_ARGS_STREAM
        pop ix
ENDIF
        ret
zero:   ld hl,32767
        ld a,1
        ld (cast_material),a
        xor a
        ld (cast_side),a
        ld c,a
        jr result
; HL unsigned magnitude; <=2 saturates exactly as the C reference.
reciprocal:
        ld a,h
        or a
        jp nz,_rc_reciprocal
        ld a,l
        cp 3
        jp nc,_rc_reciprocal
        ld hl,32767
        ret
absolute:
        bit 7,h
        ret z
        xor a
        sub l
        ld l,a
        sbc a,a
        sub h
        ld h,a
        ret
; A=0..255, DE=16-bit delta. Return floor(A*DE/256) in HL; DE preserved.
; Consume multiplier bits LSB first, adding then halving a 17-bit accumulator
; (carry:HL). Repeated integer floors equal the final product floor. RRA's
; inserted high bits are never consumed in exactly eight steps. Zero/half
; fractions are common player positions; both shortcuts remain exact.
rc_fraction_z80:
fraction:
        ld hl,0
        or a
        ret z
        cp 128
        jr nz,fraction_general
        ld h,d
        ld l,e
        srl h
        rr l
        ret
fraction_general:
        ld b,4
fraction_pair:
        rra
        jr nc,fraction_shift1
        add hl,de
fraction_shift1:
        rr h
        rr l
        rra
        jr nc,fraction_shift2
        add hl,de
fraction_shift2:
        rr h
        rr l
        djnz fraction_pair
        ret
; Low 16 bits of DE*BC; high byte is the fractional texture offset modulo256.
rc_product_z80:
product_low:
        ld hl,0
        ld a,b
        or a
        jr nz,multiply
        ; Common camera-axis magnitudes fit in C. B stays zero, so an
        ; eight-bit shift replaces the generic two-byte shift exactly.
        ld a,c
        or a
        ret z
multiply8:
        srl c
        jr nc,noadd8
        add hl,de
noadd8:
        sla e
        rl d
        ld a,c
        or a
        jr nz,multiply8
        ret
multiply:
        srl b
        rr c
        jr nc,noadd
        add hl,de
noadd:  sla e
        rl d
        ld a,b
        or c
        jr nz,multiply
        ret
