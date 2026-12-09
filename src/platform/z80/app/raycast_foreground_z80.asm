; Private fastcall RAM compositor: HL=rc_foreground_work (foreground.h).
; Precomputed actor spans remove division and C memset setup per column.
; Preserves IX/IY and all input records. No IO/callbacks. Nonreentrant scratch.
PUBLIC _rc_foreground_build
SECTION bss_compiler
fg_pixels: defs 2
fg_actors: defs 2
fg_order: defs 2
fg_depth: defs 2
fg_col: defs 1
fg_count: defs 1
fg_flash: defs 1
fg_relative: defs 1
SECTION code_compiler
_rc_foreground_build:
        push ix
        push iy
        push hl
        pop ix
        ld l,(ix+0)
        ld h,(ix+1)
        ld (fg_pixels),hl
        ld l,(ix+2)
        ld h,(ix+3)
        ld (fg_actors),hl
        ld l,(ix+4)
        ld h,(ix+5)
        ld (fg_order),hl
        ld l,(ix+6)
        ld h,(ix+7)
        ld (fg_depth),hl
        ld a,(ix+8)
        ld (fg_col),a
        ld a,(ix+9)
        ld (fg_count),a
        ld a,(ix+10)
        ld (fg_flash),a
next:   ld a,(fg_count)
        or a
        jp z,weapon
        dec a
        ld (fg_count),a
        ld hl,(fg_order)
        ld e,(hl)
        inc hl
        ld (fg_order),hl
        ld d,0
        ld h,d
        ld l,e
        add hl,hl
        add hl,de
        add hl,hl
        add hl,hl
        add hl,de
        ld de,(fg_actors)
        add hl,de
        push hl
        pop iy
        ld a,(fg_col)
        cp (iy+3)
        jp c,next
        cp (iy+4)
        jp z,bounds
        jp nc,next
bounds: ld hl,(fg_depth)
        ld e,(iy+0)
        ld d,(iy+1)
        or a
        sbc hl,de
        jp c,next
        jp z,next
        ld a,(fg_col)
        sub (iy+2)
        jp p,relative
        neg
relative:
        ld (fg_relative),a
        ld a,(iy+8)
        cp 1
        jp z,key
        cp 2
        jp z,medkit
        ld a,(iy+10)
        srl a
        srl a
        inc a
        ld c,a
        ld a,(fg_relative)
        cp c
        jr nc,arms
        ld b,(iy+5)
        ld c,(iy+9)
        ld a,$CC
        call fill
        ld a,(iy+5)
        add a,(iy+9)
        ld b,a
        ld a,(iy+10)
        sub (iy+9)
        ld c,a
        ld a,(fg_relative)
        or a
        ld a,$CC
        jr z,eye
        ld a,$FF
eye:    call fill
        ld a,(iy+5)
        add a,(iy+10)
        ld b,a
        ld c,(iy+11)
        ld a,(iy+7)
        call fill
        ld a,(fg_relative)
        or a
        jp z,next
        ld b,(iy+12)
        ld c,(iy+9)
        ld a,$DD
        call fill
        jp next
arms:   ld a,(iy+5)
        add a,(iy+10)
        ld b,a
        ld c,(iy+10)
        ld a,(iy+7)
        call fill
        jp next
medkit: ld b,(iy+5)
        ld c,(iy+6)
        ld a,$CC
        call fill
        ld a,(fg_relative)
        or a
        jr z,whole
        ld a,(iy+5)
        add a,(iy+10)
        ld b,a
        ld c,(iy+10)
        ld a,$FF
        call fill
        jp next
whole:  ld b,(iy+5)
        ld c,(iy+6)
        ld a,$FF
        call fill
        jp next
key:    ld a,(iy+10)
        srl a
        srl a
        inc a
        ld c,a
        ld a,(fg_relative)
        cp c
        jr nc,keyside
        ld b,(iy+5)
        ld c,(iy+10)
        ld a,$EE
        call fill
keyside:
        bit 7,(iy+2)
        jr nz,keybar
        ld a,(iy+2)
        ld c,a
        ld a,(fg_col)
        cp c
        jr c,keystem
        jp z,keystem
keybar: ld a,(iy+5)
        add a,(iy+10)
        ld b,a
        ld c,(iy+9)
        ld a,$EE
        call fill
keystem:
        ld a,(fg_relative)
        or a
        jp nz,next
        ld b,(iy+5)
        ld c,(iy+6)
        ld a,$EE
        call fill
        jp next
weapon: ld a,(fg_col)
        sub 35
        cp 10
        jr nc,barrel
        ld c,a
        ld a,$44
        dec c
        inc c
        jr z,grip
        ld a,c
        cp 9
        ld a,$44
        jr z,grip
        ld a,$55
grip:   ld b,126
        ld c,18
        call fill
barrel: ld a,(fg_col)
        sub 38
        cp 4
        jr nc,flash
        or a
        ld c,a
        ld a,$66
        jr z,muzzle
        ld a,c
        cp 3
        ld a,$66
        jr z,muzzle
        ld a,$44
muzzle: ld b,114
        ld c,30
        call fill
flash:  ld a,(fg_flash)
        or a
        jr z,cross
        ld a,(fg_col)
        sub 37
        cp 6
        jr nc,cross
        ld a,(fg_col)
        and 1
        ld a,$FF
        jr z,flare
        ld a,$BB
flare:  ld b,103
        ld c,11
        call fill
cross:  ld a,(fg_col)
        cp 39
        jr nz,dot
        ld b,70
        ld c,5
        ld a,$FF
        call fill
dot:    ld a,(fg_col)
        cp 40
        jr nz,done
        ld b,72
        ld c,1
        ld a,$FF
        call fill
done:   pop iy
        pop ix
        ret
; A=ink, B=row, C=count. Rows/counts preclipped; no write for count zero.
fill:   ld hl,(fg_pixels)
        ld e,b
        ld d,0
        add hl,de
        ld b,0
        inc c
        dec c
        ret z
        ld (hl),a
        dec c
        ret z
        ld d,h
        ld e,l
        inc de
        ldir
        ret
