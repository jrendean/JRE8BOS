; C __z88dk_fastcall pointer in HL, IX/IY preserved. No IO/callbacks/bank changes.
; DE=sx, HL=sy, IX=record, IY=map. Keep all record results identical to dda.c.
PUBLIC _rc_dda_walk
SECTION bss_compiler
rc_dda_count: defs 1
SECTION code_compiler
_rc_dda_walk:
        push ix
        push iy
        push hl
        pop ix
        ld l,(ix+16)
        ld h,(ix+17)
        push hl
        pop iy
        ld e,(ix+0)
        ld d,(ix+1)
        ld l,(ix+2)
        ld h,(ix+3)
        ld a,32
        ld (rc_dda_count),a
walk:   ld a,d
        cp h
        jr c,cross_x
        jr nz,cross_y
        ld a,e
        cp l
        jr nc,cross_y
cross_x:
        ld (ix+12),e
        ld (ix+13),d
        ld c,(ix+4)
        ld b,(ix+5)
        ex de,hl
        add hl,bc
        ex de,hl
        ld a,(ix+8)
        add a,(ix+10)
        ld (ix+8),a
        ld (ix+14),0
        cp 16
        jr nc,outside
        jr bounds
cross_y:
        ld (ix+12),l
        ld (ix+13),h
        ld c,(ix+6)
        ld b,(ix+7)
        add hl,bc
        ld a,(ix+9)
        add a,(ix+11)
        ld (ix+9),a
        ld (ix+14),1
        cp 16
        jr nc,outside
bounds: ld a,(ix+8)
        cp 16
        jr nc,outside
        ld a,(ix+9)
        cp 16
        jr nc,outside
        rlca
        rlca
        rlca
        rlca
        or (ix+8)
        ld c,a
        ld b,0
        push hl
        push iy
        pop hl
        add hl,bc
        ld a,(hl)
        pop hl
        or a
        jr nz,finish
        ld a,(rc_dda_count)
        dec a
        ld (rc_dda_count),a
        jr z,zero
        jp walk
outside:
        ld a,1
        jr finish
zero:   xor a
finish: ld (ix+15),a
        ld (ix+0),e
        ld (ix+1),d
        ld (ix+2),l
        ld (ix+3),h
        pop iy
        pop ix
        ret
