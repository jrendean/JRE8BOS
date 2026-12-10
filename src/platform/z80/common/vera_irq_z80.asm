; Fixed register-7 bus transport only. C owns every bit test and ack mask.
; Low-eight-bit IO decoding matches existing native VERA helpers. IX/IY and
; alternate registers preserved; CTRL/address state untouched.
PUBLIC _app_platform_vera_read_irq,_app_platform_vera_write_irq
SECTION code_compiler
_app_platform_vera_read_irq:
        in a,($67)
        ld l,a
        ret
_app_platform_vera_write_irq:
        ld a,l
        out ($67),a
        ret
