; Private C fastcall RAM-column leaf, HL=checked five-byte work record.
; Exactly 144 RAM bytes, no IO/callbacks; IX/IY and the work record preserved.
; Scratch is nonreentrant, matching the 65C02 leaf; game IRQs are disconnected.
PUBLIC _rc_wall_build
SECTION bss_compiler
rc_wall_pixels: defs 2
rc_wall_top: defs 1
rc_wall_gap: defs 1
rc_wall_fraction: defs 1
rc_wall_error: defs 1
rc_wall_remaining: defs 1
rc_wall_seam: defs 1
SECTION code_compiler
_rc_wall_build:
        push ix
        push hl
        pop ix
        ld l,(ix+3)
        ld h,(ix+4)
        ld (rc_wall_pixels),hl
        ld a,144
        sub (ix+0)
        srl a
        ld (rc_wall_top),a
        ld c,a
        ld a,$22
        call fill
        ld a,(ix+2)
        and 7
        ld a,(ix+1)
        jr nz,flat
        dec a
flat:   ld e,a
        add a,a
        add a,a
        add a,a
        add a,a
        or e
        ld c,(ix+0)
        call fill
        ld a,(rc_wall_top)
        add a,(ix+0)
        ld c,a
        ld a,144
        sub c
        ld c,a
        ld a,$33
        call fill
        ld a,(ix+1)
        cp 5
        jr c,seam
        sub 2
seam:   ld e,a
        add a,a
        add a,a
        add a,a
        add a,a
        or e
        ld (rc_wall_seam),a
        ld a,(ix+0)
        and 7
        ld (rc_wall_fraction),a
        ld a,(ix+0)
        srl a
        srl a
        srl a
        ld (rc_wall_gap),a
        xor a
        ld (rc_wall_error),a
        ld a,8
        ld (rc_wall_remaining),a
        ld hl,(rc_wall_pixels)
        ld a,(rc_wall_top)
        ld e,a
        ld d,0
        add hl,de
joint:  ld a,(rc_wall_error)
        ld c,a
        ld a,(rc_wall_fraction)
        add a,c
        ld b,0
        cp 8
        jr c,remainder
        sub 8
        inc b
remainder:
        ld (rc_wall_error),a
        ld a,(rc_wall_gap)
        add a,b
        ld e,a
        ld d,0
        cp 3
        jr c,advance
        ld a,(rc_wall_seam)
        ld (hl),a
advance:
        add hl,de
        ld a,(rc_wall_remaining)
        dec a
        ld (rc_wall_remaining),a
        jr nz,joint
        pop ix
        ret
; C=0..144, A=byte, HL=first output. Return HL just past the fill.
; Seed-and-copy avoids the C memset argument/record setup for each phase.
fill:   ld b,0
        inc c
        dec c
        ret z
        ld (hl),a
        dec c
        jr z,one
        ld d,h
        ld e,l
        inc de
        ; Remaining BC <=143. Copy the remainder then unroll groups of 16.
        ld a,c
        and 15
        jr z,groups
tail:   ldi
        dec a
        jr nz,tail
groups: ld a,b
        or c
        jr z,one
block:
        rept 16
        ldi
        endr
        jp pe,block
one:    inc hl
        ret
