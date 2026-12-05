; Private RAM-only Q8 spans. Preserve IX/IY and alternate BC/DE/HL.
; C owns validation/refill; both aligned and arbitrary flat caches are accepted.
PUBLIC _app_pcm_mix_span
EXTERN _app_pcm_mix_work
SECTION data_pcm_low
ALIGN 256
SECTION rodata_pcm_levels
ALIGN 256
SECTION code_compiler
MACRO advance next,wrapped
        add hl,bc
        exx
        dec b
        exx
        jr c,wrapped
        jp nz,next
        jp mix_done
wrapped:
        jp mix_wrapped
ENDM
MACRO read_cache low_label,high_label,aligned
        ld a,h
        exx
IF aligned
low_label:
        ld l,a
high_label:
        ld h,c
ELSE
low_label:
        add a,0
        ld l,a
high_label:
        ld a,c
        adc a,0
        ld h,a
ENDIF
        ld a,(hl)
ENDM
MACRO accumulate
        exx
        ex de,hl
        add a,(hl)
        ld (hl),a
        inc hl
        ex de,hl
ENDM
MACRO table_loop next,low_label,high_label,aligned,carry_label,gain_aligned
next:
        read_cache low_label,high_label,aligned
        ld l,a
IF gain_aligned
        ld h,d
ELSE
        ld h,0
        add hl,de
ENDIF
        ld a,(hl)
        accumulate
        advance next,carry_label
ENDM
MACRO shift_loop next,low_label,high_label,entry,scale,aligned,carry_label
next:
        read_cache low_label,high_label,aligned
entry:
        jr scale
scale:
        sra a
        sra a
        sra a
        sra a
        sra a
        sra a
        accumulate
        advance next,carry_label
ENDM
_app_pcm_mix_span:
        xor a
        ld (_app_pcm_mix_work+11),a
        exx
        push bc
        push de
        push hl
        ld de,(_app_pcm_mix_work+2)
        ld a,(_app_pcm_mix_work+10)
        ld b,a
        ld a,(_app_pcm_mix_work+1)
        ld c,a
        exx
        ; Writable app RAM: patch only private operands, once per span.
        ld a,(_app_pcm_mix_work)
        ld (full_low+1),a
        ld (fast_low+1),a
        ld (shift_low+1),a
        ld hl,(_app_pcm_mix_work+6)
        ld bc,(_app_pcm_mix_work+8)
        ld de,(_app_pcm_mix_work+4)
        ld a,(_app_pcm_mix_work+13)
        or a
        jr z,mix_table_select
        neg
        add a,6
        add a,a
        ld (shift_entry+1),a
        ld (shift_a_entry+1),a
        ld a,(_app_pcm_mix_work)
        or a
        jp z,mix_shift_aligned
        jp mix_shift
mix_table_select:
        exx
        ld a,d
        or e
        exx
        jp z,mix_silent
        exx
        ld a,e
        or a
        exx
        jr z,mix_fast_select
mix_full_select:
        ld a,(_app_pcm_mix_work)
        or a
        jp z,mix_full_aligned
        jp mix_full
mix_fast_select:
        ld a,(_app_pcm_mix_work)
        or a
        jp z,mix_fast_aligned
        jp mix_fast
        table_loop mix_full,full_low,full_high,0,full_carry,0
        table_loop mix_full_aligned,full_a_low,full_a_high,1,full_a_carry,0
        table_loop mix_fast,fast_low,fast_high,0,fast_carry,1
        table_loop mix_fast_aligned,fast_a_low,fast_a_high,1,fast_a_carry,1
        shift_loop mix_shift,shift_low,shift_high,shift_entry,shift_scale,0,shift_carry
        shift_loop mix_shift_aligned,shift_a_low,shift_a_high,shift_a_entry,shift_a_scale,1,shift_a_carry
mix_silent:
        inc de
        advance mix_silent,silent_carry
mix_wrapped:
        ld a,1
        ld (_app_pcm_mix_work+11),a
mix_done:
        ld (_app_pcm_mix_work+6),hl
        ld (_app_pcm_mix_work+4),de
        exx
        ld a,b
        ld (_app_pcm_mix_work+10),a
        pop hl
        pop de
        pop bc
        exx
        ret
