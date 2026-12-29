.import _transient_main
.import __BSS_RUN__, __BSS_SIZE__
.import __RAM_START__, __RAM_SIZE__
.importzp c_sp, ptr1, ptr2

.segment "STARTUP"

; OS/TAB runs inside console_getline_shell. Ordinary COMs may overwrite
; the submitted draft. Preserve its live cc65 stack page during completion.
.ifdef SHELL_EDIT_HELPER
stack_top = __RAM_START__ + __RAM_SIZE__ - $100
.else
stack_top = __RAM_START__ + __RAM_SIZE__
.endif

_transient_start:
        cld

        lda     #<stack_top
        sta     c_sp
        lda     #>stack_top
        sta     c_sp+1

        lda     #<__BSS_RUN__
        sta     ptr1
        lda     #>__BSS_RUN__
        sta     ptr1+1
        lda     #<__BSS_SIZE__
        sta     ptr2
        lda     #>__BSS_SIZE__
        sta     ptr2+1

        ldy     #$00
        lda     #$00

clear_bss_check:
        ldx     ptr2
        bne     clear_bss_byte
        ldx     ptr2+1
        beq     clear_bss_done

clear_bss_byte:
        sta     (ptr1),y
        inc     ptr1
        bne     clear_bss_count
        inc     ptr1+1

clear_bss_count:
        lda     ptr2
        bne     clear_bss_dec_low
        dec     ptr2+1
clear_bss_dec_low:
        dec     ptr2
        lda     #$00
        jmp     clear_bss_check

clear_bss_done:
        jsr     _transient_main
        rts
