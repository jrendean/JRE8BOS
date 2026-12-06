; Independently written odd-only Eratosthenes. Same byte bitmap, p*p start,
; odd stride and 32-operation checkpoints as app_sieve.c; see docs/performance/SIEVE.md.
; Private RAM state survives C checkpoints. ptr1 and registers are restored
; around them, so compiler temporaries are never assumed to survive a call.
.export _app_sieve_native
.import _app_sieve_flags,_app_sieve_checkpoint
.importzp ptr1
.segment "BSS"
budget: .res 1
factor: .res 1
square: .res 2
delta: .res 2
remaining: .res 2
total: .res 2
aborted: .res 1
.segment "CODE"
.macro poll
    .local ready
    dec budget
    bne ready
    jsr checkpoint
    bcc :+
    jmp cancelled
:
    lda #32
    sta budget
ready:
.endmacro
.macro advance
    .local ready
    inc ptr1
    bne ready
    inc ptr1+1
ready:
.endmacro
.macro consume
    .local ready
    lda remaining
    bne ready
    dec remaining+1
ready:
    dec remaining
    lda remaining
    ora remaining+1
.endmacro
_app_sieve_native:
    lda #32
    sta budget
    lda #<_app_sieve_flags
    sta ptr1
    lda #>_app_sieve_flags
    sta ptr1+1
    stz remaining
    lda #16
    sta remaining+1
initialize:
    lda #1
    sta (ptr1)
    advance
    poll
    consume
    bne initialize
    lda #3
    sta factor
    lda #9
    sta square
    stz square+1
    lda #16
    sta delta
    stz delta+1
next_factor:
    lda factor
    lsr
    tax
    lda _app_sieve_flags,x
    beq skip_factor
    lda square+1
    lsr
    sta ptr1+1
    lda square
    ror
    clc
    adc #<_app_sieve_flags
    sta ptr1
    lda ptr1+1
    adc #>_app_sieve_flags
    sta ptr1+1
strike:
    lda #0
    sta (ptr1)
    clc
    lda ptr1
    adc factor
    sta ptr1
    bcc :+
    inc ptr1+1
:
    poll
    lda ptr1+1
    cmp #>(_app_sieve_flags+4096)
    bcc strike
    bne skip_factor
    lda ptr1
    cmp #<(_app_sieve_flags+4096)
    bcc strike
skip_factor:
    ; Successive odd squares differ by 16,24,32,...; avoid multiplication.
    clc
    lda square
    adc delta
    sta square
    lda square+1
    adc delta+1
    sta square+1
    clc
    lda delta
    adc #8
    sta delta
    bcc :+
    inc delta+1
:
    inc factor
    inc factor
    lda factor
    cmp #91
    bcc next_factor
    lda #<(_app_sieve_flags+1)
    sta ptr1
    lda #>(_app_sieve_flags+1)
    sta ptr1+1
    lda #$FF
    sta remaining
    lda #15
    sta remaining+1
    lda #1                 ; prime 2 is outside the odd bitmap
    sta total
    stz total+1
count:
    lda (ptr1)
    beq :+
    inc total
    bne :+
    inc total+1
:
    advance
    poll
    consume
    bne count
    lda total
    ldx total+1
    rts
cancelled:
    lda #0
    tax
    rts
checkpoint:
    pha
    phx
    phy
    lda ptr1
    pha
    lda ptr1+1
    pha
    jsr _app_sieve_checkpoint
    sta aborted
    pla
    sta ptr1+1
    pla
    sta ptr1
    lda aborted
    cmp #1                 ; return carry set on cancellation
    ply
    plx
    pla
    rts
