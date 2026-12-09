; C API: void app_platform_vera_write_span(const unsigned char*, unsigned char).
; cc65 fastcall: count in A, source pointer on c_sp; callee removes that pointer.
; 0..255 bytes, no source access for zero. DATA0's VRAM increment is caller-owned.
; Source indexing is safe; keep the side-effecting $FE63 store unindexed.
.export _app_platform_vera_write_span
.export _app_platform_vera_fill_span, _app_platform_vera_fill_block
.importzp c_sp, ptr1, tmp1
.import incsp2, incsp1
.segment "CODE"
.proc _app_platform_vera_write_span
        tax
        beq done
        and #3
        sta tmp1
        txa
        lsr a
        lsr a
        tax
        ldy #0
        lda (c_sp),y
        sta ptr1
        iny
        lda (c_sp),y
        sta ptr1+1
        ldy #0
        ; Leading 0..3 bytes, followed by groups of four. No source read for
        ; count zero; page crossings use indexed source loads only.
        lda tmp1
        beq groups
head:
        lda (ptr1),y
        sta $FE63
        iny
        dec tmp1
        bne head
groups: cpx #0
        beq done
copy:   lda (ptr1),y
        sta $FE63
        iny
        lda (ptr1),y
        sta $FE63
        iny
        lda (ptr1),y
        sta $FE63
        iny
        lda (ptr1),y
        sta $FE63
        iny
        dex
        bne copy
done:   jmp incsp2
.endproc
.proc _app_platform_vera_fill_span
        tax
        beq done
        lda (c_sp)
fill:   sta $FE63
        dex
        bne fill
done:   jmp incsp1
.endproc
.proc _app_platform_vera_fill_block
        ldx #0
fill:   sta $FE63
        dex
        bne fill
        rts
.endproc
