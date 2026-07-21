PUBLIC _system_start
EXTERN _system_main
EXTERN __BSS_head
EXTERN __BSS_UNINITIALIZED_head

STACK_TOP:       EQU 0x87FF

SECTION code_crt_init

_system_start:
        ld      sp, STACK_TOP
        ld      hl, __BSS_head
        ld      de, __BSS_head + 1
        ld      bc, __BSS_UNINITIALIZED_head - __BSS_head
        ld      a, b
        or      c
        jr      z, _clear_bss_done
        ld      (hl), 0
        ldir
_clear_bss_done:
        call    _system_main
        ret
