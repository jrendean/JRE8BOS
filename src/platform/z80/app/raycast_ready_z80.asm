; Ordinary C ready-ray adapter: p at SP+2, byte column at SP+4, hit at SP+5.
; Decode once from SP; save hit as the future cast argument and p as a local.
; C begin owns angle selection. Source/map remain live. No I/O or new BSS.
; IX/IY and alternate registers are untouched (nested leaves preserve them).
PUBLIC _rc_ray_ready
EXTERN _rc_ray_terms,_rc_ray_cached,_rc_ray_setup,_rc_cast
SECTION code_compiler
_rc_ray_ready:
        ld hl,2
        add hl,sp
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld b,(hl)
        push bc                 ; hit: reused as the first pushed cast arg.
        push de                 ; p: kept across cold setup.
        ld b,a                  ; Column stays in B until setup needs it.
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        ld de,_rc_ray_terms
        add hl,de
        ld a,(hl)
        inc hl
        or (hl)
        dec hl
        jr nz,ready
        push hl                 ; Keep e across cold setup.
        push hl                 ; Ordinary C entry pointer argument.
        ld a,b
        push af
        inc sp                  ; One-byte column argument.
        call _rc_ray_setup
        pop bc
        inc sp                  ; Remove three setup argument bytes.
        pop hl
ready:  ld (_rc_ray_cached),hl
        pop bc                  ; p; hit is now in the cast argument position.
        ld de,6
        add hl,de
        ld e,(hl)
        inc hl
        ld d,(hl)
        push de                 ; dy
        dec hl
        dec hl
        dec hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        push de                 ; dx
        push bc                 ; p
        call _rc_cast
        ld hl,8
        add hl,sp
        ld sp,hl                ; Remove exactly hit/dy/dx/p, restoring entry SP.
        ld hl,0
        ld (_rc_ray_cached),hl
        ret
