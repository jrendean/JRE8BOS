; Test-only ordinary fastcall adapters for the actual production leaves.
PUBLIC _fill_dense_probe, _fill_even_probe
EXTERN rc_fill_dense_z80, rc_fill_even_z80
SECTION code_compiler
MACRO unpack
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld a,(hl)
        inc hl
        ld b,(hl)
        ex de,hl
ENDM
_fill_dense_probe:
        unpack
        jp rc_fill_dense_z80
_fill_even_probe:
        unpack
        jp rc_fill_even_z80
