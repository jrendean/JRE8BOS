; C rc_project(p,x,y,depth*,lateral*) ordinary stack ABI, IX/IY preserved.
; Map deltas <=4096 and sine/cosine <=256: signed 24-bit products/sums exact.
; Sum BEFORE Q8 rounding; negative fractions truncate toward zero once.
; No IO/callbacks, nonreentrant private scratch. Cache invalidated by BSS clear.
PUBLIC _rc_project
IFNDEF RC_SINE_NATIVE
EXTERN _rc_sin
ENDIF
SECTION bss_compiler
proj_dx: defs 2
proj_dy: defs 2
proj_cos: defs 2
proj_sin: defs 2
proj_key: defs 1
proj_depth: defs 2
proj_side: defs 2
proj_sum: defs 3
proj_sign: defs 1
SECTION code_compiler
_rc_project:
        push ix
        ld ix,0
        add ix,sp
        push iy
        ld l,(ix+4)
        ld h,(ix+5)
        push hl
        pop iy
        ld l,(ix+6)
        ld h,(ix+7)
        ld e,(iy+0)
        ld d,(iy+1)
        or a
        sbc hl,de
        ld (proj_dx),hl
        ld l,(ix+8)
        ld h,(ix+9)
        ld e,(iy+2)
        ld d,(iy+3)
        or a
        sbc hl,de
        ld (proj_dy),hl
        ld l,(ix+10)
        ld h,(ix+11)
        ld (proj_depth),hl
        ld l,(ix+12)
        ld h,(ix+13)
        ld (proj_side),hl
        ld a,(proj_key)
        ld b,a
        ld a,(iy+4)
        or 128
        cp b
        jr z,cached
        ld (proj_key),a
        and 127
        push af
        inc sp
        call _rc_sin
        inc sp
        ld (proj_sin),hl
        ld a,(proj_key)
        add a,32
        push af
        inc sp
        call _rc_sin
        inc sp
        ld (proj_cos),hl
cached: ld hl,(proj_dx)
        ld de,(proj_cos)
        call multiply
        ld (proj_sum),hl
        ld a,c
        ld (proj_sum+2),a
        ld hl,(proj_dy)
        ld de,(proj_sin)
        call multiply
        call sum_q8
        ld de,(proj_depth)
        call store
        ld hl,(proj_dy)
        ld de,(proj_cos)
        call multiply
        ld (proj_sum),hl
        ld a,c
        ld (proj_sum+2),a
        ld hl,(proj_dx)
        ld de,(proj_sin)
        call multiply
        call negate24
        call sum_q8
        ld de,(proj_side)
        call store
        pop iy
        pop ix
        ret
store:  ex de,hl
        ld (hl),e
        inc hl
        ld (hl),d
        ret
; C:HL + saved signed24, then truncate toward zero /256. Return HL signed16.
sum_q8:
        ld de,(proj_sum)
        add hl,de
        ld a,(proj_sum+2)
        adc a,c
        ld c,a
        bit 7,c
        jr z,shift
        ld a,l
        or a
        jr z,shift
        ld de,256
        add hl,de
        jr nc,shift
        inc c
shift:  ld l,h
        ld h,c
        ret
; HL signed delta, DE signed coefficient <=256. Return signed C:HL.
multiply:
        ld a,h
        xor d
        and 128
        ld (proj_sign),a
        bit 7,h
        call nz,abs_hl
        bit 7,d
        jr z,positive
        xor a
        sub e
        ld e,a
        sbc a,a
        sub d
        ld d,a
positive:
        ld a,d
        or a
        jr z,small
        ld c,h
        ld h,l
        ld l,0
        jr signed
small:  ld a,e
        ex de,hl
        ld hl,0
        ld c,l
        ld b,8
bitloop:
        add hl,hl
        rl c
        add a,a
        jr nc,advance
        add hl,de
        jr nc,advance
        inc c
advance:djnz bitloop
signed: ld a,(proj_sign)
        or a
        ret z
negate24:
        xor a
        sub l
        ld l,a
        ld a,0
        sbc a,h
        ld h,a
        ld a,0
        sbc a,c
        ld c,a
        ret
abs_hl: xor a
        sub l
        ld l,a
        sbc a,a
        sub h
        ld h,a
        ret

IFDEF RC_SINE_NATIVE
; Ordinary C byte argument at SP+2. Same exact interpolated quarter samples
; as model.c; peak 256 is separate. Preserve IX/IY and alternate registers.
PUBLIC _rc_sin
SECTION rodata_compiler
sine_quarter: defb 0,12,25,37,50,62,74,86,98,109,121,131,142,152,162,171,181,189,198,205,213,219,226,231,237,241,245,248,251,253,255,255
SECTION code_compiler
_rc_sin:
        ld hl,2
        add hl,sp
        ld a,(hl)
        ld c,a
        and 63
        cp 33
        jr c,sine_folded
        neg
        add a,64
sine_folded:
        cp 32
        ld hl,256
        jr z,sine_sign
        ld e,a
        ld d,0
        ld hl,sine_quarter
        add hl,de
        ld l,(hl)
        ld h,0
sine_sign:
        bit 6,c
        ret z
        xor a
        sub l
        ld l,a
        sbc a,a
        sub h
        ld h,a
        ret
ENDIF
