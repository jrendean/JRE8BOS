; Ordinary C rc_ratio64(side,depth): signed side at SP+2, depth at SP+4.
; Return signed six-bit ratio in L, saturated to +/-64. Mirrors geometry.c,
; including 16-bit remainder wrap outside the positive projection domain.
; No memory scratch, IO/callbacks, IX/IY or alternate-bank use.
PUBLIC _rc_ratio64
SECTION code_compiler
_rc_ratio64:
        ld hl,2
        add hl,sp
        ld c,(hl)
        inc hl
        ld b,(hl)
        inc hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld h,b
        ld l,c
        bit 7,h
        ld a,0
        jr z,sign_ready
        xor a
        sub l
        ld l,a
        sbc a,a
        sub h
        ld h,a
        ld a,1
sign_ready:
        push af
        or a
        sbc hl,de
        jr c,fraction
        ld c,64
        jr result
fraction:
        add hl,de
        ld c,0
        ld b,6
bit_loop:
        add hl,hl
        ; Before each shift the six-bit quotient is <=31. SLA both doubles
        ; it and clears carry for the unsigned compare, matching C's wrap.
        sla c
        sbc hl,de
        jr nc,accepted
        add hl,de
        jr next_bit
accepted:
        inc c
next_bit:
        djnz bit_loop
result: ld l,c
        pop af
        or a
        ret z
        ld a,l
        neg
        ld l,a
        ret
