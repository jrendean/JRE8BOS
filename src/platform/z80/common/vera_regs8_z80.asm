; Optional raw transport: C fastcall HL -> eight register/value pairs.
; Caller owns every register index, value, ordering and CTRL policy.
; No source writes, callbacks, IX/IY or alternate-bank use. Low-eight-bit
; IO decode is the existing board contract, also used by the span helpers.
PUBLIC _app_platform_vera_write_regs8
SECTION code_driver
_app_platform_vera_write_regs8:
        rept 8
        ld a,(hl)
        add a,$60
        ld c,a
        inc hl
        ld a,(hl)
        out (c),a
        inc hl
        endr
        ret
