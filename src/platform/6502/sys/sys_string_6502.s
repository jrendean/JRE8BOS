; Original implementations of the sys_util.h contracts for cc65's C ABI.
; Rightmost argument in A/X (char in A), remaining pointer on the C stack;
; callee removes it. Scratch uses only cc65 caller-clobbered zero page.
; No writable code, persistent storage, bank switches or interrupt changes.
.setcpu "65C02"
.export _sys_strcmp, _sys_strchr, _sys_strlen
.import popptr1
.importzp ptr1, ptr2, tmp1
.segment "CODE"

_sys_strcmp:
        sta ptr2
        stx ptr2+1
        jsr popptr1
        ldy #0
compare:
        lda (ptr1),y
        cmp (ptr2),y
        bne difference
        cmp #0
        beq equal
        iny
        bne compare
        inc ptr1+1
        inc ptr2+1
        bra compare
difference:
        ; Preserve the exact unsigned-byte difference, not only its sign.
        sec
        sbc (ptr2),y
        ldx #0
        bcs compare_done
        dex
compare_done:
        rts
equal:
        ldx #0
        rts

_sys_strchr:
        sta tmp1
        jsr popptr1
        ldy #0
find:
        lda (ptr1),y
        cmp tmp1
        beq found
        cmp #0
        beq missing
        iny
        bne find
        inc ptr1+1
        bra find
found:
        tya
        clc
        adc ptr1
        ldx ptr1+1
        bcc find_done
        inx
find_done:
        rts
missing:
        lda #0
        tax
        rts

_sys_strlen:
        sta ptr1
        stx ptr1+1
        ldx #0
        ldy #0
length:
        lda (ptr1),y
        beq length_done
        iny
        bne length
        inc ptr1+1
        inx
        bra length
length_done:
        tya
        rts
