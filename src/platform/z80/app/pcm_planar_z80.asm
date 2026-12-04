; z88dk SDCC stack ABI: return, data pointer, count byte; caller cleans args.
; Preserve IX/IY and alternate registers. Caller reserves 2*count FIFO bytes.
PUBLIC _app_platform_vera_pcm_write_planar
SECTION code_compiler
_app_platform_vera_pcm_write_planar:
        ld hl,2
        add hl,sp
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        or a
        ret z
        ld b,a
        ld c,$7D
        ld l,a
        ld h,0
        add hl,de
        ex de,hl
pcm_planar_frame:
        outi
        ex de,hl
        ld a,(hl)
        out (c),a
        inc hl
        ex de,hl
        ld a,b
        or a
        jr nz,pcm_planar_frame
        ret
