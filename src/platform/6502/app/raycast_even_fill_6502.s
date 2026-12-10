; Private assembly-only shared span leaf. ptr2=RAM pixels, A=ink,
; Y=source row, X=count, endpoint<=144. Touch only even source slots and
; return Y at the original endpoint. No IO, callbacks or other scratch ZP.
.export rc_fill_even_6502
.importzp ptr2
.segment "BSS"
span_end: .res 1
span_ink: .res 1
.segment "CODE"
rc_fill_even_6502:
        sta span_ink
        sty span_end
        txa
        clc
        adc span_end
        sta span_end
        tya
        lsr a
        bcc aligned
        iny
aligned:cpy span_end
        bcs done
        lda span_ink
span:   sta (ptr2),y
        iny
        iny
        cpy span_end
        bcc span
done:   ldy span_end
        rts
