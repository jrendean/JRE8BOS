; Raw address triple: high/increment in A, low word on C software stack.
; Preserve shared C register policy; all MMIO stores are absolute unindexed.
.export _app_platform_vera_write_address
.importzp c_sp
.import incsp2
.segment "CODE"
.proc _app_platform_vera_write_address
        pha
        ldy #0
        lda (c_sp),y
        sta $FE60
        iny
        lda (c_sp),y
        sta $FE61
        pla
        sta $FE62
        jmp incsp2
.endproc
