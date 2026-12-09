; Private fastcall HL=144 source bytes, IX/IY unchanged. Low-eight-bit IO
; decoding is the existing board contract also used by OTIR. Eight pairs per
; branch beat two OTIR streams: each RAM byte is loaded only once.
PUBLIC _rc_column_pair_span
EXTERN _rc_column_half
SECTION code_compiler
_rc_column_pair_span:
        ld a,(_rc_column_half)
        or a
        jr nz,half
        ld b,18
loop:
        rept 8
        ld a,(hl)
        out ($63),a
        out ($64),a
        inc hl
        endr
        djnz loop
        ret
half:   ld b,9
hloop:
        rept 8
        ld a,(hl)
        out ($63),a
        out ($64),a
        inc hl
        inc hl
        endr
        djnz hloop
        ret
