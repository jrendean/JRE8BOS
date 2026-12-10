; Test-only C fastcall adapter to the actual production fraction leaf.
PUBLIC _rc_fraction_test
PUBLIC _rc_product_test
EXTERN rc_fraction_z80
EXTERN rc_product_z80
SECTION code_compiler
_rc_fraction_test:
        ld a,(hl)
        inc hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        jp rc_fraction_z80
_rc_product_test:
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld b,(hl)
        jp rc_product_z80
