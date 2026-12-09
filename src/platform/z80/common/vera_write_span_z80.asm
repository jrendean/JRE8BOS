; Ordinary C ABI (zsdcc): return/source/count at SP+0/+2/+4; caller cleans args.
; Preserve IX/IY; clobber caller-saved AF/BC/HL. The board decodes low I/O bits,
; so OTIR's varying upper port byte does not change the DATA0 port ($63).
; Explicit zero guard: OTIR with B=0 would otherwise emit 256 bytes.
PUBLIC _app_platform_vera_write_span
PUBLIC _app_platform_vera_fill_span
PUBLIC _app_platform_vera_fill_block
SECTION code_driver
_app_platform_vera_write_span:
        push ix
        ld ix,0
        add ix,sp
        ld b,(ix+6)
        ld a,b
        or a
        jr z,done
        ld l,(ix+4)
        ld h,(ix+5)
        ld c,$63
        otir
done:   pop ix
        ret
_app_platform_vera_fill_span:
        push ix
        ld ix,0
        add ix,sp
        ld b,(ix+5)
        ld a,b
        or a
        jr z,fill_done
        ld a,(ix+4)
        ld c,$63
fill:   out (c),a
        djnz fill
fill_done:
        pop ix
        ret
_app_platform_vera_fill_block:
        ld hl,2
        add hl,sp
        ld a,(hl)
        ld b,0
        ld c,$63
block:  out (c),a
        djnz block
        ret
