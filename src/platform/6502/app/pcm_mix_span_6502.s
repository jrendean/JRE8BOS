; Private bounded RAM span; no OS/bank calls. C owns refill and validation.
.export _app_pcm_mix_span
.import _app_pcm_mix_work
.importzp ptr1,ptr2,ptr3,tmp1,tmp2,tmp3,tmp4
.segment "CODE"
; Source-level sharing keeps the three measured hot paths' phase rules identical.
.macro advance next, phase_y
        inc ptr3
        bne :+
        inc ptr3+1
:       clc
        lda tmp1
        adc tmp3
        sta tmp1
        .if phase_y
            tya
        .else
            lda tmp2
        .endif
        adc tmp4
        .if phase_y
            tay
        .else
            sta tmp2
        .endif
        dex
        .if phase_y
            bcs @wrapped_y
        .else
            bcs @wrapped
        .endif
        bne next
        .if phase_y
            sty tmp2
        .endif
        bra @done
.endmacro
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
        lda _app_pcm_mix_work+13
        beq @select
        ; The COM is writable RAM and this span has one nonreentrant producer.
        ; Patch only the branch operand, once per span, to skip unused shifts.
        eor #$FF
        clc
        adc #7
        sta @scale_entry+1
        asl
        clc
        adc @scale_entry+1
        sta @scale_entry+1
        bra @shifted
@select:
        cpx #0
        beq @mute
        ldx _app_pcm_mix_work+10
@table:
        ldy tmp2
        lda (ptr1),y
        cmp #128
        and #127
        tay
        lda (ptr2),y
        bcc @sum
        sbc _app_pcm_mix_work+12
@sum:
        clc
        adc (ptr3)
        sta (ptr3)
        advance @table,0
@shifted:
        ldx _app_pcm_mix_work+10
        ldy tmp2
@shift_sample:
        lda (ptr1),y
@scale_entry:
        bra *+2
        .repeat 6
            cmp #128
            ror
        .endrepeat
        clc
        adc (ptr3)
        sta (ptr3)
        advance @shift_sample,1
@mute:
        ldx _app_pcm_mix_work+10
        ldy tmp2
@silent:
        advance @silent,1
@wrapped_y:
        sty tmp2
@wrapped:
        lda #1
        sta _app_pcm_mix_work+11
@done:
        stx _app_pcm_mix_work+10
        lda ptr3
        sta _app_pcm_mix_work+4
        lda ptr3+1
        sta _app_pcm_mix_work+5
        lda tmp1
        sta _app_pcm_mix_work+6
        lda tmp2
        sta _app_pcm_mix_work+7
        rts
