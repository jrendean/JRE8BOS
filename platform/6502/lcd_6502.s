.export _lcd_init_asm
.export _lcd_putc_asm
.export _lcd_clear_asm

.include "io.inc"

.segment "CODE"

LCD_DATA_MASK = LCD_D4 | LCD_D5 | LCD_D6 | LCD_D7
LCD_CTRL_MASK = LCD_RS | LCD_RW | LCD_E1
LCD_KEEP_E2_MASK = $ff - (LCD_RS | LCD_RW | LCD_E1 | LCD_DATA_MASK)
LCD_CLEAR_RW_MASK = $ff - LCD_RW
LCD_CLEAR_DATA_MASK = $ff - LCD_DATA_MASK
LCD_CLEAR_E1_MASK = $ff - LCD_E1

_lcd_init_asm:
    pha
    lda #(LCD_CTRL_MASK | LCD_DATA_MASK)
    sta LCD_DDR
    lda LCD_PORT
    and #LCD_KEEP_E2_MASK
    sta LCD_PORT

    lda #$30
    jsr lcd_write_init_nibble
    jsr lcd_delay
    lda #$30
    jsr lcd_write_init_nibble
    jsr lcd_delay
    lda #$30
    jsr lcd_write_init_nibble
    jsr lcd_delay
    lda #$20
    jsr lcd_write_init_nibble
    jsr lcd_delay

    lda #$28            ; 4-bit, 2-line command set, 5x8 font.
    jsr lcd_write_command
    lda #$0c            ; Display on, cursor off.
    jsr lcd_write_command
    lda #$01
    jsr lcd_write_command
    jsr lcd_long_delay
    lda #$06            ; Increment cursor, no display shift.
    jsr lcd_write_command
    pla
    rts

_lcd_putc_asm:
    pha
    jsr lcd_write_data
    pla
    rts

_lcd_clear_asm:
    pha
    lda #$01
    jsr lcd_write_command
    jsr lcd_long_delay
    pla
    rts

lcd_write_command:
    pha
    lda LCD_PORT
    and #($ff - (LCD_RS | LCD_RW))
    sta LCD_PORT
    pla
    jsr lcd_write_byte
    jsr lcd_delay
    rts

lcd_write_data:
    pha
    lda LCD_PORT
    and #LCD_CLEAR_RW_MASK
    ora #LCD_RS
    sta LCD_PORT
    pla
    jsr lcd_write_byte
    jsr lcd_delay
    rts

lcd_write_byte:
    pha
    jsr lcd_write_high_nibble
    pla
    asl
    asl
    asl
    asl
    jsr lcd_write_high_nibble
    rts

lcd_write_init_nibble:
    jmp lcd_write_high_nibble

lcd_write_high_nibble:
    and #$f0
    sta lcd_nibble
    lda LCD_PORT
    and #LCD_CLEAR_DATA_MASK
    ora lcd_nibble
    sta LCD_PORT
    jsr lcd_pulse_enable
    rts

lcd_pulse_enable:
    lda LCD_PORT
    ora #LCD_E1
    sta LCD_PORT
    nop
    nop
    lda LCD_PORT
    and #LCD_CLEAR_E1_MASK
    sta LCD_PORT
    rts

lcd_delay:
    phx
    ldx #$80
@delay_loop:
    dex
    bne @delay_loop
    plx
    rts

lcd_long_delay:
    phx
    ldx #$20
@long_delay_loop:
    jsr lcd_delay
    dex
    bne @long_delay_loop
    plx
    rts

.segment "BSS"
lcd_nibble:
    .res 1
