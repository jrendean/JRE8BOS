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
EXTERN __BSS_head
EXTERN __BSS_UNINITIALIZED_head

RAMBEG:	EQU 0x8000
RAMEND:	EQU 0xffff
ROMSIZE:	EQU 0x8000
STACK_TOP:       EQU 0xFEFF

SECTION code_crt_init

_start:
		DI
        ld      sp, STACK_TOP   ; Keep $FF00-$FFFF reserved for runtime state
        call    _clear_bss
_main_loop:
        call    _main           ; Call main
        jr      _main_loop      ; Loop forever if main returns

_clear_bss:
        ld      hl, __BSS_head
        ld      de, __BSS_head + 1
        ld      bc, __BSS_UNINITIALIZED_head - __BSS_head
        ld      a, b
        or      c
        ret     z
        ld      (hl), 0
        dec     bc
        ld      a, b
        or      c
        ret     z
        ldir
        ret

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

SECTION bss_driver

_z80_reg_af:       DEFS 2
_z80_reg_bc:       DEFS 2
_z80_reg_de:       DEFS 2
_z80_reg_hl:       DEFS 2
_z80_reg_ix:       DEFS 2
_z80_reg_iy:       DEFS 2
_z80_reg_sp:       DEFS 2
_z80_reg_af_alt:   DEFS 2
_z80_reg_bc_alt:   DEFS 2
_z80_reg_de_alt:   DEFS 2
_z80_reg_hl_alt:   DEFS 2
_z80_reg_i:        DEFS 1
_z80_reg_r:        DEFS 1
