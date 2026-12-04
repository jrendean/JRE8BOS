; Private RAM-only span. Preserve IX/IY and the alternate register bank; no calls.
PUBLIC _app_pcm_mix_span
EXTERN _app_pcm_mix_work
SECTION code_compiler
_app_pcm_mix_span:
        xor a
        ld (_app_pcm_mix_work+11),a
        exx
        push bc
        push de
        push hl
        ld hl,(_app_pcm_mix_work)
        ld de,(_app_pcm_mix_work+2)
        ld a,d
        or e
        exx
        ld hl,(_app_pcm_mix_work+6)
        ld bc,(_app_pcm_mix_work+8)
        ld de,(_app_pcm_mix_work+4)
        jr z,mix_silent
mix_sample:
        ld a,h
        exx
        ld c,a
        ld b,0
        add hl,bc
        ld a,(hl)
        sbc hl,bc                 ; Valid 256-byte arrays cannot wrap: ADD left C=0.
        ld c,a
        ex de,hl
        add hl,bc
        ld a,(hl)
        sbc hl,bc
        ex de,hl
        exx
        ex de,hl
        add a,(hl)
        ld (hl),a
        inc hl
        ex de,hl
        add hl,bc
        ld a,(_app_pcm_mix_work+10)
        dec a                     ; DEC preserves the phase carry.
        ld (_app_pcm_mix_work+10),a
        jr c,mix_wrapped
        jr nz,mix_sample
        jr mix_done
mix_silent:
        inc de
        add hl,bc
        ld a,(_app_pcm_mix_work+10)
        dec a
        ld (_app_pcm_mix_work+10),a
        jr c,mix_wrapped
        jr nz,mix_silent
        jr mix_done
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
