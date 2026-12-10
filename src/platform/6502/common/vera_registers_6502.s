; Raw C ABI register transport. Shared C owns register selection, masks and
; packet contents. All MMIO stores are unindexed, including variable registers.
; Optional exports keep independently selected SDK backends out of the image.
.importzp ptr1,ptr2
.segment "CODE"
.ifdef APP_VERA_IRQ_NATIVE
.export _app_platform_vera_read_irq,_app_platform_vera_write_irq
.proc _app_platform_vera_read_irq
        ldx #0
        lda $FE67
        rts
.endproc
.proc _app_platform_vera_write_irq
        sta $FE67
        rts
.endproc
.endif
.ifdef APP_VERA_REGS8_NATIVE
.export _app_platform_vera_write_regs8
.proc _app_platform_vera_write_regs8
        sta ptr1
        stx ptr1+1
        lda #$FE
        sta ptr2+1
        ldy #0
        ldx #8
pair:   lda (ptr1),y
        clc
        adc #$60
        sta ptr2
        iny
        lda (ptr1),y
        sta (ptr2)
        iny
        dex
        bne pair
        rts
.endproc
.endif
