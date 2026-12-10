; Private fastcall HL=144 source bytes, IX/IY unchanged. Low-eight-bit IO
; decoding is the existing board contract also used by OTIR. The direct path
; loads each RAM byte once. Optional OUTI combines the second write, pointer
; increment and sample count, rereading the same immutable source byte.
PUBLIC _rc_column_pair_span
PUBLIC rc_column_full_groups,rc_column_half_groups
EXTERN _rc_column_half
SECTION code_compiler
_rc_column_pair_span:
        ld a,(_rc_column_half)
        or a
        jr nz,half
        ld b,18
rc_column_full_groups:
IFDEF RC_COLUMN_OUTI
        ; Preserve the shared B=group-count entry contract for partial rows.
        ld a,b
        add a,a
        add a,a
        add a,a
        ld b,a
        ld c,$64
pair_full_outi:
        rept 8
        ld a,(hl)
        out ($63),a
        outi
        endr
        jp nz,pair_full_outi
        ret
ELSE
loop:
        rept 8
        ld a,(hl)
        out ($63),a
        out ($64),a
        inc hl
        endr
        djnz loop
        ret
ENDIF
half:   ld b,9
rc_column_half_groups:
IFDEF RC_COLUMN_OUTI
        ld a,b
        add a,a
        add a,a
        add a,a
        ld b,a
        ld c,$64
pair_half_outi:
        rept 8
        ld a,(hl)
        out ($63),a
        outi
        inc hl
        endr
        jp nz,pair_half_outi
        ret
ELSE
hloop:
        rept 8
        ld a,(hl)
        out ($63),a
        out ($64),a
        inc hl
        inc hl
        endr
        djnz hloop
        ret
ENDIF

; Partial transport shares the group writers above. Omit it entirely for
; full-column-only and C-row builds.
IFDEF RC_COLUMN_ROWS_NATIVE
; C fastcall HL -> {source pointer, sampled count 1..144}. Shared C owns
; both port addresses/increments and row parity. Raw paired transport only;
; IX/IY and the alternate bank preserved. Source/work record unchanged.
PUBLIC _rc_column_pair_rows
SECTION code_compiler
_rc_column_pair_rows:
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld c,(hl)
        ex de,hl
        ld a,c
        and 7
        ld e,a
        ld b,c
        srl b
        srl b
        srl b
        ld a,(_rc_column_half)
        or a
        jr nz,rows_half
        inc e
        dec e
        jr z,rows_fullgroups
rows_fullhead:
        ld a,(hl)
        out ($63),a
        out ($64),a
        inc hl
        dec e
        jr nz,rows_fullhead
rows_fullgroups:
        inc b
        dec b
        ret z
        jp rc_column_full_groups
rows_half:
        inc e
        dec e
        jr z,rows_halfgroups
rows_halfhead:
        ld a,(hl)
        out ($63),a
        out ($64),a
        inc hl
        inc hl
        dec e
        jr nz,rows_halfhead
rows_halfgroups:
        inc b
        dec b
        ret z
        jp rc_column_half_groups

ENDIF
