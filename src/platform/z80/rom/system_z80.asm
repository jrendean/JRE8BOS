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
