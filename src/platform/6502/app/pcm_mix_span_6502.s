; Private bounded RAM-only span; C owns voices, refill, validation and lifecycle.
.export _app_pcm_mix_span
.import _app_pcm_mix_work
.importzp ptr1,ptr2,ptr3,tmp1,tmp2,tmp3,tmp4
.segment "CODE"
_app_pcm_mix_span:
        stz _app_pcm_mix_work+11
        lda _app_pcm_mix_work
        sta ptr1
        lda _app_pcm_mix_work+1
        sta ptr1+1
        lda _app_pcm_mix_work+2
        sta ptr2
        lda _app_pcm_mix_work+3
        sta ptr2+1
        ora ptr2
        tax
        lda _app_pcm_mix_work+4
        sta ptr3
        lda _app_pcm_mix_work+5
        sta ptr3+1
        lda _app_pcm_mix_work+6
        sta tmp1
        lda _app_pcm_mix_work+7
        sta tmp2
        lda _app_pcm_mix_work+8
        sta tmp3
        lda _app_pcm_mix_work+9
        sta tmp4
@sample:
        cpx #0
        beq @advance
        ldy tmp2
        lda (ptr1),y
        tay
        lda (ptr2),y
        clc
        adc (ptr3)
        sta (ptr3)
@advance:
        inc ptr3
        bne @phase
        inc ptr3+1
@phase:
        clc
        lda tmp1
        adc tmp3
        sta tmp1
        lda tmp2
        adc tmp4
        sta tmp2
        dec _app_pcm_mix_work+10 ; DEC leaves the phase carry intact.
        bcs @wrapped
        bne @sample
        bra @done
@wrapped:
        lda #1
        sta _app_pcm_mix_work+11
@done:
        lda ptr3
        sta _app_pcm_mix_work+4
        lda ptr3+1
        sta _app_pcm_mix_work+5
        lda tmp1
        sta _app_pcm_mix_work+6
        lda tmp2
        sta _app_pcm_mix_work+7
        rts
