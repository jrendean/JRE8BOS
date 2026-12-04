; RAM-only spans; preserve IX/IY and alternate registers. No calls or bank changes.
PUBLIC _app_pcm_mix_span
EXTERN _app_pcm_mix_work
SECTION code_compiler
MACRO advance next
        add hl,bc
        ld a,(_app_pcm_mix_work+10)
        dec a
        ld (_app_pcm_mix_work+10),a
        jp c,mix_wrapped
        jp nz,next
        jp mix_done
ENDM
_app_pcm_mix_span:
        xor a
        ld (_app_pcm_mix_work+11),a
        exx
        push bc
        push de
        push hl
        ld hl,(_app_pcm_mix_work)
        ld de,(_app_pcm_mix_work+2)
        exx
        ld hl,(_app_pcm_mix_work+6)
        ld bc,(_app_pcm_mix_work+8)
        ld de,(_app_pcm_mix_work+4)
        ld a,(_app_pcm_mix_work+13)
        or a
        jr z,mix_select
        ; Writable app RAM, single producer: choose the unrolled shift suffix.
        neg
        add a,6
        add a,a
        ld (mix_scale_entry+1),a
        jr mix_shifted
mix_select:
        exx
        ld a,d
        or e
        exx
        jp z,mix_silent
mix_sample:
        ld a,h
        exx
        ld c,a
        ld b,0
        add hl,bc
        ld a,(hl)
        sbc hl,bc
        ld c,a
        ex de,hl
        push hl
        add hl,bc
        ld a,(hl)
        pop hl
        ex de,hl
        exx
        ex de,hl
        add a,(hl)
        ld (hl),a
        inc hl
        ex de,hl
        advance mix_sample
mix_shifted:
        ld a,h
        exx
        ld c,a
        ld b,0
        add hl,bc
        ld a,(hl)
        sbc hl,bc
mix_scale_entry:
        jr mix_scale
mix_scale:
        sra a
        sra a
        sra a
        sra a
        sra a
        sra a
        exx
        ex de,hl
        add a,(hl)
        ld (hl),a
        inc hl
        ex de,hl
        advance mix_shifted
mix_silent:
        inc de
        advance mix_silent
mix_wrapped:
        ld a,1
        ld (_app_pcm_mix_work+11),a
mix_done:
        ld (_app_pcm_mix_work+6),hl
        ld (_app_pcm_mix_work+4),de
        exx
        pop hl
        pop de
        pop bc
        exx
        ret
