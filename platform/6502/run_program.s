.export _system_run_program
.importzp c_sp, ptr1

.segment "CODE"

_system_run_program:
        sta     ptr1
        stx     ptr1+1

        lda     c_sp
        pha
        lda     c_sp+1
        pha

        jsr     call_program

        pla
        sta     c_sp+1
        pla
        sta     c_sp
        rts

call_program:
        jmp     (ptr1)
