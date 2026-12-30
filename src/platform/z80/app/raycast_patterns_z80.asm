; HL -> 144 packed scanlines or NULL. Bit 7 is the first row.
; An edge cell with three inks resolves to the first and last distinct.
PUBLIC _rc_pattern_column
SECTION code_compiler
_rc_pattern_column:
        ld b,18
        ld a,h
        or l
        jp z,clear
cell:
        ld d,(hl)
        ld e,d
        inc hl
        ld c,1
        REPT 7
        ld a,(hl)
        inc hl
        cp d
        scf                 ; SCF preserves the equality flag
        jr z,ASMPC+4        ; skip the two one-byte instructions below
        ld e,a
        or a
        rl c
        ENDR
        ld a,c
        out ($64),a
        ld a,e
        and 240
        ld c,a
        ld a,d
        and 15
        or c
        out ($63),a
        djnz cell
        ret
clear:
        out ($63),a
        djnz clear
        ret
