PUBLIC _start           ; Entry point
PUBLIC _capture_registers_asm
PUBLIC _z80_reg_af
PUBLIC _z80_reg_bc
PUBLIC _z80_reg_de
PUBLIC _z80_reg_hl
PUBLIC _z80_reg_ix
PUBLIC _z80_reg_iy
PUBLIC _z80_reg_sp
PUBLIC _z80_reg_af_alt
PUBLIC _z80_reg_bc_alt
PUBLIC _z80_reg_de_alt
PUBLIC _z80_reg_hl_alt
PUBLIC _z80_reg_i
PUBLIC _z80_reg_r
EXTERN _main            ; C main function

RAMEND:	EQU 0xffff

_start:
		DI
        ld      sp, RAMEND      ; Initialize stack pointer to top of RAM
		call    _main           ; Call main
		jp      _start          ; Loop forever if main returns

_capture_registers_asm:
        ld      (_z80_reg_bc), bc
        ld      (_z80_reg_de), de
        ld      (_z80_reg_hl), hl
        ld      (_z80_reg_ix), ix
        ld      (_z80_reg_iy), iy
        ld      (_z80_reg_sp), sp

        push    af
        pop     hl
        ld      (_z80_reg_af), hl

        exx
        ld      (_z80_reg_bc_alt), bc
        ld      (_z80_reg_de_alt), de
        ld      (_z80_reg_hl_alt), hl
        exx

        ex      af, af'
        push    af
        pop     hl
        ld      (_z80_reg_af_alt), hl
        ex      af, af'

        ld      a, i
        ld      (_z80_reg_i), a
        ld      a, r
        ld      (_z80_reg_r), a
        ret

_z80_reg_af:       DEFW 0
_z80_reg_bc:       DEFW 0
_z80_reg_de:       DEFW 0
_z80_reg_hl:       DEFW 0
_z80_reg_ix:       DEFW 0
_z80_reg_iy:       DEFW 0
_z80_reg_sp:       DEFW 0
_z80_reg_af_alt:   DEFW 0
_z80_reg_bc_alt:   DEFW 0
_z80_reg_de_alt:   DEFW 0
_z80_reg_hl_alt:   DEFW 0
_z80_reg_i:        DEFB 0
_z80_reg_r:        DEFB 0
