; Exact C fastcall HL -> HL. Reuse z88dk's public unsigned divider entry;
; this removes the C-to-stack-ABI adapter, not the proven division algorithm.
; Library contract: HL dividend, DE divisor, HL quotient, AF/BC/DE clobbered.
; IX/IY preserved. Zero and denominator 256 keep the game's exact semantics.
PUBLIC _rc_reciprocal
EXTERN l0_divu_16_16x16
IFDEF RC_RECIP_TABLE
EXTERN _rc_small_recip
ENDIF
SECTION code_compiler
_rc_reciprocal:
IFDEF RC_RECIP_TABLE
        ; The common ray denominators fit 0..303. Larger public inputs keep
        ; the exact library divider. No table padding or alignment required.
        ld a,h
        cp 2
        jr nc,fallback
        or a
        jr z,small
        ld a,l
        cp 48
        jr nc,fallback
small:  add hl,hl
        ld de,_rc_small_recip
        add hl,de
        ld e,(hl)
        inc hl
        ld h,(hl)
        ld l,e
        ret
fallback:
ENDIF
        ld a,h
        or a
        jr nz,wide
        ld a,l
        or a
        jr z,zero
divide: ex de,hl
        ld hl,$ffff
        jp l0_divu_16_16x16
wide:   dec a
        jr nz,divide
        ld a,l
        or a
        jr nz,divide
        ld hl,255
        ret
zero:   ld hl,$ffff
        ret
