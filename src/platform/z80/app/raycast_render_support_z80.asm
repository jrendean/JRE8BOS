; Renderer support leaves, independently selectable from their C references.
; Grouping does not link unused coverage, pair-tag or order implementations.
IFDEF RC_ORDER_NATIVE_Z80
; C fastcall L=index 0..79 -> L=column. Same center-out even/odd pairs as
; render_order.c and the 65C02 helper. No scratch/IO; IX/IY/alternate preserved.
PUBLIC _rc_render_column
SECTION code_compiler
_rc_render_column:
        ld a,l
        and 1
        ld c,a
        ld a,l
        srl a
        srl a
        jr c,order_right
        add a,a
        neg
        add a,38
        jr order_pair
order_right:
        add a,a
        add a,40
order_pair:
        add a,c
        ld l,a
        ret

ENDIF

IFDEF RC_WALL_PAIR_LEAF
; C fastcall L=column 0..79. Return L=paired odd column, or 255 when the
; previous foreground could survive in its partner. C owns reuse lifetime/mode
; decisions. Live actor masks, no IO/scratch, IX/IY/alternate bank untouched.
PUBLIC _rc_wall_pair_tag
EXTERN _rc_actor_columns
SECTION code_compiler
_rc_wall_pair_tag:
        ld a,l
        and 1
        jr nz,pair_blocked
        ld a,l
IFDEF RC_WALL_PAIR_OVERPAINT
        sub 40
        cp 5
ELSE
        sub 35
        cp 10
ENDIF
        jr c,pair_blocked
        ld e,l
        ld d,0
        ld hl,_rc_actor_columns
        add hl,de
        ld a,(hl)
        or a
        jr nz,pair_blocked
        ld l,e
        inc l
        ret
pair_blocked:
        ld l,255
        ret

ENDIF

IFDEF RC_COVERAGE_NATIVE
; Ordinary C rc_coverage_build(actors*), eight 13-byte projected records.
; Height owns visibility. Clamp the right edge to 79, then OR each identity bit
; into its inclusive coverage_span. Same contract as foreground_coverage.c; no IO or
; callbacks, no scratch RAM, source unchanged, IX/IY/alternate registers saved.
PUBLIC _rc_coverage_build
EXTERN _rc_actor_columns
SECTION code_compiler
_rc_coverage_build:
        push ix
        ld hl,4
        add hl,sp
        ld e,(hl)
        inc hl
        ld d,(hl)
        push de
        pop ix
        ld hl,_rc_actor_columns
        ld (hl),0
        ld de,_rc_actor_columns+1
        ld bc,79
        ldir
        ld d,1
        ld e,8
coverage_actor:
        ld a,(ix+6)
        or a
        jr z,coverage_next
        ld a,(ix+4)
        cp 80
        jr c,coverage_bounded
        ld a,79
coverage_bounded:
        sub (ix+3)
        jr c,coverage_next
        inc a
        ld b,a
        ld hl,_rc_actor_columns
        ld a,(ix+3)
        add a,l
        ld l,a
        jr nc,coverage_span
        inc h
coverage_span:
        ld a,(hl)
        or d
        ld (hl),a
        inc hl
        djnz coverage_span
coverage_next:
        ld bc,13
        add ix,bc
        sla d
        dec e
        jr nz,coverage_actor
        pop ix
        ret

ENDIF
