PUBLIC _transient_start
EXTERN _transient_main
EXTERN __BSS_head
EXTERN __BSS_UNINITIALIZED_head

SECTION code_crt_init

_transient_start:
        ld      hl, __BSS_head
        ld      de, __BSS_head + 1
        ld      bc, __BSS_UNINITIALIZED_head - __BSS_head
        ld      (hl), 0
        ldir
        call    _transient_main
        ret
