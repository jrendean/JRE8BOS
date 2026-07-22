PUBLIC _stage0_start
EXTERN _stage0_main
EXTERN __BSS_head
EXTERN __BSS_UNINITIALIZED_head

STACK_TOP:       EQU 0x83FF

SECTION code_crt_init

_stage0_start:
        di
        ld      sp, STACK_TOP
        ld      hl, __BSS_head
        ld      de, __BSS_head + 1
        ld      bc, __BSS_UNINITIALIZED_head - __BSS_head
        ld      a, b
        or      c
        jr      z, _clear_bss_done
        ld      (hl), 0
        dec     bc
        ld      a, b
        or      c
        jr      z, _clear_bss_done
        ldir
_clear_bss_done:
        call    _stage0_main
        ret
