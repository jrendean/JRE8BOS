; cc65 fastcall: count in A, data pointer on the software stack (callee pops).
; Caller reserves 2*count FIFO bytes. Unindexed MMIO stores, no bank/OS calls.
.export _app_platform_vera_pcm_write_planar
.import popax
.importzp ptr1,ptr2
.segment "CODE"
_app_platform_vera_pcm_write_planar:
        pha
        jsr popax
        sta ptr1
        stx ptr1+1
        pla
        tax
        beq @done
        clc
        adc ptr1
        sta ptr2
        lda ptr1+1
        adc #0
        sta ptr2+1
        ldy #0
@frame:
        lda (ptr1),y
        sta $FE7D
        lda (ptr2),y
        sta $FE7D
        iny
        dex
        bne @frame
@done:
        rts
