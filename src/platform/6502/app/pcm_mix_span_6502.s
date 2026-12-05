; Bounded RAM span. C owns source refill, gain policy and argument validation.
; X is the output index; all indexed loads/stores here address ordinary RAM.
.export _app_pcm_mix_span
.import _app_pcm_mix_work
.importzp tmp1,tmp2,tmp3,tmp4
.segment "CODE"
.macro advance next, phase_y, limit
        clc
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
        inx
        .if phase_y
            bcs @wrapped_y
        .else
            bcs @wrapped
        .endif
limit:
        cpx #0
        bne next
        .if phase_y
            sty tmp2
        .endif
        bra @done
.endmacro
_app_pcm_mix_span:
        stz _app_pcm_mix_work+11
        ; Private operands live in writable app RAM, one producer only.
        lda _app_pcm_mix_work
        sta @table_source+1
        sta @shift_source+1
        lda _app_pcm_mix_work+1
        sta @table_source+2
        sta @shift_source+2
        lda _app_pcm_mix_work+2
        sta @table_load+1
        lda _app_pcm_mix_work+3
        sta @table_load+2
        ora _app_pcm_mix_work+2
        tax
        lda _app_pcm_mix_work+4
        sta @table_sum+1
        sta @table_store+1
        sta @shift_sum+1
        sta @shift_store+1
        lda _app_pcm_mix_work+5
        sta @table_sum+2
        sta @table_store+2
        sta @shift_sum+2
        sta @shift_store+2
        lda _app_pcm_mix_work+6
        sta tmp1
        lda _app_pcm_mix_work+7
        sta tmp2
        lda _app_pcm_mix_work+8
        sta tmp3
        lda _app_pcm_mix_work+9
        sta tmp4
        lda _app_pcm_mix_work+10
        sta @table_limit+1
        sta @shift_limit+1
        sta @silent_limit+1
        lda _app_pcm_mix_work+13
        beq @select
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
        ldx #0
@table:
        ldy tmp2
@table_source:
        lda $FFFF,y
        cmp #128
        and #127
        tay
@table_load:
        lda $FFFF,y
        bcc @sum
        sbc _app_pcm_mix_work+12
@sum:
        clc
@table_sum:
        adc $FFFF,x
@table_store:
        sta $FFFF,x
        advance @table,0,@table_limit
@shifted:
        ldx #0
        ldy tmp2
@shift_sample:
@shift_source:
        lda $FFFF,y
@scale_entry:
        bra *+2
        .repeat 6
            cmp #128
            ror
        .endrepeat
        clc
@shift_sum:
        adc $FFFF,x
@shift_store:
        sta $FFFF,x
        advance @shift_sample,1,@shift_limit
@mute:
        ldx #0
        ldy tmp2
@silent:
        advance @silent,1,@silent_limit
@wrapped_y:
        sty tmp2
@wrapped:
        lda #1
        sta _app_pcm_mix_work+11
@done:
        stx tmp3
        lda _app_pcm_mix_work+10
        sec
        sbc tmp3
        sta _app_pcm_mix_work+10
        txa
        clc
        adc _app_pcm_mix_work+4
        sta _app_pcm_mix_work+4
        lda _app_pcm_mix_work+5
        adc #0
        sta _app_pcm_mix_work+5
        lda tmp1
        sta _app_pcm_mix_work+6
        lda tmp2
        sta _app_pcm_mix_work+7
        rts
