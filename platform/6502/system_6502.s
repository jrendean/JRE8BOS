.export _start
.export _capture_registers_asm
.export _mos6502_reg_a
.export _mos6502_reg_x
.export _mos6502_reg_y
.export _mos6502_reg_p
.export _mos6502_reg_sp
.import _main

.segment "BSS"
_mos6502_reg_a:  .res 1
_mos6502_reg_x:  .res 1
_mos6502_reg_y:  .res 1
_mos6502_reg_p:  .res 1
_mos6502_reg_sp: .res 1

.segment "CODE"
_start:
; todo
		jmp    _main           ; Call main
		jmp      _start          ; Loop forever if main returns

_capture_registers_asm:
        sta     _mos6502_reg_a
        stx     _mos6502_reg_x
        sty     _mos6502_reg_y
        php
        pla
        sta     _mos6502_reg_p
        tsx
        stx     _mos6502_reg_sp
        rts
