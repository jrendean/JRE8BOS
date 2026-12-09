; Private ordinary C rc_ray_setup(column,entry*): column SP+2, entry SP+3.
; Exact camera-plane products; sine/cosine are cached by the C angle adapter.
; Writes only entry dx/dy (+4/+6), preserves IX/IY, no callbacks or IO.
PUBLIC _rc_ray_setup
EXTERN _rc_ray_cos,_rc_ray_sine
SECTION bss_compiler
ray_camera: defs 1
ray_left: defs 1
SECTION code_compiler
_rc_ray_setup:
        push ix
        ld ix,0
        add ix,sp
        ld a,(ix+4)
        ld l,(ix+5)
        ld h,(ix+6)
        push hl
        pop ix
        ld c,a
        xor a
        ld (ray_left),a
        ld a,c
        cp 40
        jr nc,right
        ld a,128
        ld (ray_left),a
        ld a,c
        add a,a
        add a,a
        neg
        add a,158
        jr camera
right:  add a,a
        add a,a
        sub 158
camera: ld (ray_camera),a
        ld hl,(_rc_ray_sine)
        call magnitude
        call high_product
        ld c,a
        ld b,0
        ld a,(ray_left)
        ld e,a
        ld a,(_rc_ray_sine+1)
        xor e
        call m,negative
        ld hl,(_rc_ray_cos)
        or a
        sbc hl,bc
        ld (ix+4),l
        ld (ix+5),h
        ld hl,(_rc_ray_cos)
        call magnitude
        call high_product
        ld c,a
        ld b,0
        ld a,(ray_left)
        ld e,a
        ld a,(_rc_ray_cos+1)
        xor e
        call m,negative
        ld hl,(_rc_ray_sine)
        add hl,bc
        ld (ix+6),l
        ld (ix+7),h
        pop ix
        ret
negative:
        xor a
        sub c
        ld c,a
        sbc a,a
        ld b,a
        ret
magnitude:
        bit 7,h
        ret z
        xor a
        sub l
        ld l,a
        sbc a,a
        sub h
        ld h,a
        ret
; High byte of magnitude(0..256)*camera(0..158), exactly.
high_product:
        ld a,h
        or a
        ld a,(ray_camera)
        ret nz
        ld d,a
        ld e,l
        xor a
        ld b,8
bitloop:
        srl d
        jr nc,noadd
        add a,e
noadd:  rra
        djnz bitloop
        ret
