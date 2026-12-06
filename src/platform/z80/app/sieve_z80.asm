; Independently written odd-only Eratosthenes; see app_sieve.c and docs/performance/SIEVE.md.
; Identical bitmap/work/checkpoint scope. Preserve IX/IY and alternate regs.
; Main registers are saved around C checkpoints; no compiler register assumptions.
PUBLIC _app_sieve_native
EXTERN _app_sieve_flags,_app_sieve_checkpoint
SECTION bss_compiler
square: defs 2
delta: defs 2
SECTION code_compiler
MACRO poll
    LOCAL ready
    djnz ready
    call checkpoint
    jp c,cancelled
    ld b,32
ready:
ENDM
_app_sieve_native:
    push ix
    ld b,32
    ld hl,_app_sieve_flags
    ld de,4096
initialize:
    ld (hl),1
    inc hl
    poll
    dec de
    ld a,d
    or e
    jr nz,initialize
    ld de,3
    ld hl,9
    ld (square),hl
    ld hl,16
    ld (delta),hl
next_factor:
    ld h,d
    ld l,e
    srl h
    rr l
    push bc
    ld bc,_app_sieve_flags
    add hl,bc
    ld a,(hl)
    pop bc
    or a
    jr z,skip_factor
    ld hl,(square)
    srl h
    rr l
    push bc
    ld bc,_app_sieve_flags
    add hl,bc
    pop bc
strike:
    ld (hl),0
    add hl,de
    poll
    ld a,h
    cp (_app_sieve_flags+4096)/256
    jr c,strike
    jr nz,skip_factor
    ld a,l
    cp (_app_sieve_flags+4096)%256
    jr c,strike
skip_factor:
    ; (p+2)^2-p^2 = 4*p+4: update the difference by eight each factor.
    push bc
    ld hl,(square)
    ld bc,(delta)
    add hl,bc
    ld (square),hl
    ld hl,8
    add hl,bc
    ld (delta),hl
    pop bc
    inc de
    inc de
    ld a,e
    cp 91
    jr c,next_factor
    ld hl,_app_sieve_flags+1
    ld de,4095
    ld ix,1
count:
    ld a,(hl)
    or a
    jr z,count_next
    inc ix
count_next:
    inc hl
    poll
    dec de
    ld a,d
    or e
    jr nz,count
    push ix
    pop hl
    pop ix
    ret
cancelled:
    ld hl,0
    pop ix
    ret
checkpoint:
    push bc
    push de
    push hl
    call _app_sieve_checkpoint
    ld a,l
    pop hl
    pop de
    pop bc
    or a
    ret z
    scf
    ret
