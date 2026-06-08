.export _led_init_asm
.export _led1_on_asm
.export _led1_off_asm

.include "io.inc"

.segment "CODE"
_led_init_asm:
    lda #(PIN_LED | LCD_RS | LCD_RW | LCD_E1 | LCD_D4 | LCD_D5 | LCD_D6 | LCD_D7)
    sta VIA2_DDRA
rts

_led1_on_asm:
    pha
    lda LED_PORT ; load existing values
    ora PIN_LED  ; or the value to set led pin on
    sta LED_PORT 
    pla
        rts

_led1_off_asm:
    pha
    lda LED_PORT ; load existing values
    eor PIN_LED  ; eor the value to set the led pin off
    sta LED_PORT
    pla
    rts
