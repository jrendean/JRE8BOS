; Renderer-only exact height: C fastcall HL distance -> L height (2..144).
; Bounded shortcut and single-entry memo mirror wall_height.c. Zero follows
; the saturating reciprocal. Live hits, textures and depths are never cached.
; No IO/callbacks; IX/IY preserved, no alternate register bank.
PUBLIC _rc_wall_height
EXTERN _rc_reciprocal
SECTION bss_compiler
height_key: defs 2
height_value: defs 1
SECTION code_compiler
_rc_wall_height:
        ld a,h
        cp 2
        jr nc,far_check
        or a
        jr z,near
        ld a,l
        cp 200                 ; $01C7=455 is the last full-height distance
        jr c,near
        jr cache
far_check:
        cp $55
        jr c,cache
        jr nz,far
        ld a,l
        cp $56                 ; $5556=21846 is the first minimum height
        jr nc,far
cache:  ld de,(height_key)
        ld a,h
        xor d
        jr nz,divide
        ld a,l
        xor e
        jr nz,divide
        ld a,(height_value)
        ld l,a
        ld h,0
        ret
divide:
        ; Initial key zero is outside this domain; no validity byte needed.
        ld (height_key),hl
        call _rc_reciprocal
        ld a,l
        ld (height_value),a
        ret
near:   ld hl,144
        ret
far:    ld hl,2
        ret
