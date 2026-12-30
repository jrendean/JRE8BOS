; Fastcall HL points to a 144-row wall or is null for a transparent stripe.
; VERA address and stride belong to the shared C caller.
PUBLIC _rc_tile_attributes
SECTION code_compiler
_rc_tile_attributes:
        ld b,18
        ld a,h
        or l
        jr z,clear
        inc hl
        ld de,4
next:
        ld a,(hl)
        and 15
        ld c,a
        add hl,de
        ld a,(hl)
        and 240
        or c
        out ($63),a
        add hl,de
        djnz next
        ret
clear:
        out ($63),a
        djnz clear
        ret
