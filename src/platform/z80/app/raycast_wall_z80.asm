; Private C fastcall RAM-column leaf, HL=checked five-byte work record.
; 144 RAM rows, only even slots in 40R; IX/IY and work record preserved. No IO.
; Scratch is nonreentrant, matching the 65C02 leaf; game IRQs are disconnected.
IFDEF RC_WALL_PLANS
EXTERN _rc_wall_plan
IFDEF RC_PACKED_JOINTS
EXTERN _rc_joint_masks
ELSE
EXTERN _rc_joint_rows
ENDIF
ENDIF
PUBLIC _rc_wall_build
EXTERN _rc_column_half,rc_fill_even_z80,rc_fill_dense_z80
SECTION bss_compiler
rc_wall_pixels: defs 2
rc_wall_top: defs 1
rc_wall_seam: defs 1
SECTION code_compiler
IFDEF RC_WALL_CACHE_NATIVE
PUBLIC _rc_wall_cached_build
EXTERN _rc_wall_cache_key,_rc_foreground_written
; HL=work; tail-call the ordinary painter on a miss. Do not borrow IX/IY or
; alternate registers. Caller owns frame/mode/buffer lifetime (wall.h).
_rc_wall_cached_build:
        push hl
        ld a,(_rc_foreground_written)
        or a
        jr nz,cache_miss
        ld a,(_rc_wall_cache_key)
        cp (hl)
        jr nz,cache_miss
        inc hl
        ld a,(_rc_wall_cache_key+1)
        cp (hl)
        jr nz,cache_miss
        inc hl
        ld a,(_rc_wall_cache_key+2)
        cp (hl)
        jr nz,cache_miss
        pop hl
        ret
cache_miss:
        pop hl
        push hl
        ld de,_rc_wall_cache_key
        ld bc,3
        ldir
        pop hl
        jp _rc_wall_build
ENDIF
_rc_wall_build:
        push ix
        push hl
        pop ix
        ld l,(ix+3)
        ld h,(ix+4)
        ld (rc_wall_pixels),hl
        ld a,144
        sub (ix+0)
        srl a
        ld (rc_wall_top),a
        ld c,a
        ld a,$22
        call fill
        ld a,(ix+2)
        and 7
        ld a,(ix+1)
        jr nz,flat
        dec a
flat:   ld e,a
        add a,a
        add a,a
        add a,a
        add a,a
        or e
        ld c,(ix+0)
        call fill
        ld a,(rc_wall_top)
        add a,(ix+0)
        ld c,a
        ld a,144
        sub c
        ld c,a
        ld a,$33
        call fill
        ; No segment can reach three rows when height <=16.
        ld a,(ix+0)
        cp 17
IFDEF RC_SEAM_SPLIT
        jp c,done
ELSE
        jr c,done
ENDIF
        ld a,(ix+1)
        cp 5
        jr c,seam
        sub 2
seam:   ld e,a
        add a,a
        add a,a
        add a,a
        add a,a
        or e
        ld (rc_wall_seam),a
IFDEF RC_WALL_PLANS
        ld a,(_rc_wall_plan)
        or a
        jr z,original
IFDEF RC_PACKED_JOINTS
        ld a,(ix+0)
        and 7
        ld l,a
        ld h,0
        ld de,_rc_joint_masks
        add hl,de
        ld c,(hl)
        ld hl,(rc_wall_pixels)
        ld a,(rc_wall_top)
        add a,(ix+0)
        dec a
        ld e,a
        ld d,0
        add hl,de
        ld a,(_rc_column_half)
        or a
        jr z,paint_sill
        ld a,(rc_wall_pixels)
        xor l
        and 1
        jr nz,original
paint_sill:
        ld (hl),$11
        ld a,(_rc_column_half)
        or a
        jr nz,original
        ld a,(ix+0)
        cp 24
        jr c,original         ; at 17..23 only some seams are visible
        srl a
        srl a
        srl a
        ld d,a
        ld hl,(rc_wall_pixels)
        ld a,l
        or a
        jr nz,original
        ld a,(rc_wall_top)
        ld l,a
        ld a,(rc_wall_seam)
        ld e,a
        ld (hl),a
        REPT 7
        sla c
        ld a,l
        adc a,d
        ld l,a
        ld (hl),e
        ENDR
        jp done
ELSE
        ld a,(ix+0)
        sub 17
        ld l,a
        ld h,0
        ld de,_rc_joint_rows
        add hl,de
        ld de,128
        ld bc,(rc_wall_pixels)
        ld a,c
        or a
        jr nz,original       ; unaligned columns need normal address arithmetic
        ld a,(rc_wall_seam)
        REPT 8
        ld c,(hl)
        ld (bc),a
        add hl,de
        ENDR
        ld a,(rc_wall_top)
        add a,(ix+0)
        dec a
        ld c,a
        ld a,$11
        ld (bc),a
        jp done
ENDIF
original:
ENDIF
        ; Quotient/fraction/error/count stay in D/C/E/B for eight joints.
        ; No C callbacks, IO, or alternate register bank.
        ld a,(ix+0)
        ld c,a
        srl a
        srl a
        srl a
        ld d,a
        ld a,c
        and 7
        ld c,a
        ld e,0
        ld b,8
        ld hl,(rc_wall_pixels)
        ld a,(rc_wall_top)
        add a,l
        ld l,a
        jr nc,jointready
        inc h
jointready:
IFDEF RC_SEAM_SPLIT
        ; Mode is stable for the complete column. Full rows need no repeated
        ; half-mode/parity test at each joint; the sampled loop stays below.
        ld a,(_rc_column_half)
        or a
        jr nz,joint
fulljoint:
        ld a,e
        add a,c
        cp 8
        jr c,fullshort
        sub 8
        ld e,a
        ld a,d
        inc a
        jr fullgap
fullshort:
        ld e,a
        ld a,d
fullgap:
        cp 3
        jr c,fulladvance
        push af
        ld a,(rc_wall_seam)
        ld (hl),a
        pop af
fulladvance:
        add a,l
        ld l,a
        jr nc,fullnext
        inc h
fullnext:
        djnz fulljoint
        jr done
ENDIF
joint:  ld a,e
        add a,c
        cp 8
        jr c,shortgap
        sub 8
        ld e,a
        ld a,d
        inc a
        jr gap
shortgap:
        ld e,a
        ld a,d
gap:    cp 3
        jr c,advance
        push af
IFNDEF RC_SEAM_SPLIT
        ld a,(_rc_column_half)
        or a
        jr z,drawjoint
ENDIF
        ld a,(rc_wall_pixels)
        xor l
        and 1
        jr nz,skipjoint
drawjoint:
        ld a,(rc_wall_seam)
        ld (hl),a
skipjoint:
        pop af
advance:
        add a,l
        ld l,a
        jr nc,nextjoint
        inc h
nextjoint:
        djnz joint
done:   pop ix
        ret
; C=0..144, A=byte, HL=first output. Return HL just past the fill.
; Direct stores avoid C memset adapters and seed/copy RAM reads.
fill:   inc c
        dec c
        ret z
        ld e,a
        ld a,(_rc_column_half)
        or a
        jr nz,halffill
        ld a,e
        jp rc_fill_dense_z80
halffill:
        ld a,(rc_wall_pixels)
        xor l
        and 1
        ld b,a
        ld a,e
        jp rc_fill_even_z80
