; Test-only fastcall adapter to the actual production camera product.
PUBLIC _ray_product_probe
EXTERN rc_ray_product_z80,ray_camera
SECTION code_compiler
_ray_product_probe:
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        ld (ray_camera),a
        ex de,hl
        call rc_ray_product_z80
        ld l,a
        ret
