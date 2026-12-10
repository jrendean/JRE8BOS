; Test-only C pointer adapter to the actual production camera-product leaf.
.export _ray_product_probe
.import ray_camera,rc_ray_product_6502
.importzp ptr1
.segment "CODE"
.proc _ray_product_probe
        sta ptr1
        stx ptr1+1
        ldy #2
        lda (ptr1),y
        sta ray_camera
        ldy #0
        lda (ptr1),y
        pha
        iny
        lda (ptr1),y
        tax
        pla
        jmp rc_ray_product_6502
.endproc
