; RAM painting spans kept together: both compositors use the same dense/even
; kernels. Public entry contracts are unchanged; local labels are namespaced.
; Shared internal span leaf: HL=RAM start, B=source row parity, C=1..144,
; A=ink. Touch only even source-row slots; return HL at original endpoint.
; Four sampled stores per branch. IX/IY preserved, no IO/callbacks.
; The in-page path uses INC L. Crossing/end-at-page spans retain INC HL.
PUBLIC rc_fill_even_z80
SECTION bss_compiler
span_ink: defs 1
SECTION code_compiler
MACRO even_setup aligned
        ld e,c
        ld d,0
        push hl
        add hl,de
        ex (sp),hl
        bit 0,b
        jr z,aligned
        inc hl
        dec c
aligned:
        ld a,c
        inc a
        srl a
        ld c,a
        and 3
        ld d,a
        ld b,c
        srl b
        srl b
        ld a,(span_ink)
ENDM
rc_fill_even_z80:
        ld (span_ink),a
        ld a,l
        add a,c
        jr c,even_wide
        even_setup even_fast_aligned
        inc d
        dec d
        jr z,even_fast_groups
even_fast_head:
        ld (hl),a
        inc l
        inc l
        dec d
        jr nz,even_fast_head
even_fast_groups:
        inc b
        dec b
        jr z,even_done
even_fast_block:
        rept 4
        ld (hl),a
        inc l
        inc l
        endr
        djnz even_fast_block
        jr even_done
even_wide:   even_setup even_wide_aligned
        inc d
        dec d
        jr z,even_groups
even_head:   ld (hl),a
        inc hl
        inc hl
        dec d
        jr nz,even_head
even_groups: inc b
        dec b
        jr z,even_done
even_block:
        rept 4
        ld (hl),a
        inc hl
        inc hl
        endr
        djnz even_block
even_done:   pop hl
        ret

; Shared RAM span leaf: HL=first byte, A=ink, C=1..144 bytes.
; Returns HL just past the span. IX/IY preserved, no IO/callbacks or scratch
; memory. Count setup is shared by the in-page and crossing paths.
PUBLIC rc_fill_dense_z80
SECTION code_compiler
rc_fill_dense_z80:
        ld e,a
        ld a,c
        and 7
        ld d,a
        ld b,c
        srl b
        srl b
        srl b
        ld a,l
        add a,c
        ld a,e
        jr c,dense_wide
        inc d
        dec d
        jr z,dense_fast_groups
dense_fast_tail:
        ld (hl),a
        inc l
        dec d
        jr nz,dense_fast_tail
dense_fast_groups:
        inc b
        dec b
        ret z
dense_fast_block:
        rept 8
        ld (hl),a
        inc l
        endr
        djnz dense_fast_block
        ret
dense_wide:   inc d
        dec d
        jr z,dense_wide_groups
dense_wide_tail:
        ld (hl),a
        inc hl
        dec d
        jr nz,dense_wide_tail
dense_wide_groups:
        inc b
        dec b
        ret z
dense_wide_block:
        rept 8
        ld (hl),a
        inc hl
        endr
        djnz dense_wide_block
        ret
