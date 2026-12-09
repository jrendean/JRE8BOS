; Rejected performance experiment, never linked by the shipping game.
; SO3's C constant-dividend code is faster. Retained only to reproduce results.
; Exact unsigned reciprocal, C fastcall HL -> HL. IX/IY preserved.
PUBLIC _rc_reciprocal
SECTION code_compiler
_rc_reciprocal:
        ld a,h
        or l
        jr z,zero
        ex de,hl
        ld hl,0
        ld bc,$ffff
        ld a,16
divide: sla c
        rl b
        adc hl,hl
        jr c,subtract
        or a
        sbc hl,de
        jr nc,accepted
        add hl,de
        jr next
subtract:
        or a
        sbc hl,de
accepted:
        inc c
next:   dec a
        jr nz,divide
        ld h,b
        ld l,c
        ret
zero:   ld hl,$ffff
        ret
