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

RAMBEG:	EQU 0x8000
RAMEND:	EQU 0xffff
ROMSIZE:	EQU 0x8000
STACK_TOP:       EQU 0xFEFF

_start:
		DI
        ld      hl, 0x0000      ; Source: ROM base
        ld      de, RAMBEG      ; Destination: RAM base
        ld      bc, ROMSIZE     ; Copy full 32KB ROM image
        ldir

        ; Transfer execution to the relocated startup code in RAM.
        ld      hl, _start_ram
        ld      de, RAMBEG
        add     hl, de
        jp      (hl)

_start_ram:
        ld      sp, STACK_TOP   ; Keep $FF00-$FFFF reserved for runtime state
_start_ram_loop:
        call    _main           ; Call main
        jr      _start_ram_loop ; Loop forever if main returns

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
