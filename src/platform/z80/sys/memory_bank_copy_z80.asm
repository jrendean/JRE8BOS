; Resident RAM-to-RAM memcpy. Private SDCC callee ABI: ret,dest,source,length.
; Mapping and validation belong to common C. Preserve IX/IY and alternate regs.
PUBLIC _memory_bank_copy_z80
SECTION code_compiler
_memory_bank_copy_z80:
        pop af
        pop de
        pop hl
        pop bc
        push af
        ld a,b
        or c
        ret z
        ld a,c
        and 15
        jr z,copy_blocks
copy_prefix:
        ldi
        ld a,c
        and 15
        jr nz,copy_prefix
        ld a,b
        or c
        ret z
copy_blocks:
        REPT 16
            ldi
        ENDR
        jp pe,copy_blocks
        ret
