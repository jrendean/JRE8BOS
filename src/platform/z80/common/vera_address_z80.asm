; Ordinary C ABI: low word at SP+2, high/increment byte at SP+4.
; Raw transport only; CTRL/address-port policy remains in shared C.
PUBLIC _app_platform_vera_write_address
SECTION code_driver
_app_platform_vera_write_address:
        ld hl,2
        add hl,sp
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        ld c,$60
        out (c),e
        inc c
        out (c),d
        inc c
        out (c),a
        ret
