PUBLIC _lcd_init_asm
PUBLIC _lcd_putc_asm
PUBLIC _lcd_clear_asm

INCLUDE "io_z80.inc"

lcd_all_output  equ     $80
lcd_a_input     equ     $90

lcd_enable      equ     $0f
lcd_disable     equ     $0e
lcd_read        equ     $0d
lcd_write       equ     $0c
lcd_command     equ     $0a
lcd_data        equ     $0b

_lcd_init_asm:
    push    ix
    ld      c, lcd_control
    ld      a, lcd_all_output
    out     (c), a

    ld      a, $30
    call    lcd_command_8bit
    ld      a, $30
    call    lcd_command_8bit
    ld      a, $30
    call    lcd_command_8bit
    ld      a, $20
    call    lcd_command_8bit

    ld      a, $28           ; 4-bit, 2-line command set, 5x8 font.
    call    lcd_command_4bit
    ld      a, $0c           ; Display on, cursor off.
    call    lcd_command_4bit
    ld      a, $01
    call    lcd_command_4bit
    ld      a, $06           ; Increment cursor, no display shift.
    call    lcd_command_4bit
    pop     ix
    ret

_lcd_putc_asm:
    push    ix
    call    lcd_busy_wait
    call    lcd_data_4bit
    pop     ix
    ret

_lcd_clear_asm:
    push    ix
    ld      a, $01
    call    lcd_command_4bit
    pop     ix
    ret

lcd_command_8bit:
    ld      c, lcd_control
    ld      d, lcd_command
    out     (c), d
    ld      d, lcd_write
    out     (c), d
    srl     a
    srl     a
    srl     a
    srl     a
    out     (lcd_port_a), a
    ld      d, lcd_enable
    out     (c), d
    ld      d, lcd_disable
    out     (c), d
    call    lcd_busy_wait
    ret

lcd_command_4bit:
    push    af
    ld      c, lcd_control
    ld      d, lcd_command
    out     (c), d
    ld      d, lcd_write
    out     (c), d
    srl     a
    srl     a
    srl     a
    srl     a
    out     (lcd_port_a), a
    ld      d, lcd_enable
    out     (c), d
    ld      d, lcd_disable
    out     (c), d

    pop     af
    and     $0f
    ld      d, lcd_write
    out     (c), d
    out     (lcd_port_a), a
    ld      d, lcd_enable
    out     (c), d
    ld      d, lcd_disable
    out     (c), d
    call    lcd_busy_wait
    ret

lcd_data_4bit:
    push    af
    ld      c, lcd_control
    ld      d, lcd_data
    out     (c), d
    ld      d, lcd_write
    out     (c), d
    srl     a
    srl     a
    srl     a
    srl     a
    out     (lcd_port_a), a
    ld      d, lcd_enable
    out     (c), d
    ld      d, lcd_disable
    out     (c), d

    pop     af
    and     $0f
    ld      d, lcd_write
    out     (c), d
    out     (lcd_port_a), a
    ld      d, lcd_enable
    out     (c), d
    ld      d, lcd_disable
    out     (c), d
    ret

lcd_busy_wait:
    push    af
    ld      c, lcd_control
    ld      d, lcd_a_input
    out     (c), d
    ld      d, lcd_read
    out     (c), d
    ld      d, lcd_command
    out     (c), d
lcd_busy_again:
    ld      d, lcd_enable
    out     (c), d
    in      a, (lcd_port_a)
    ld      d, lcd_disable
    out     (c), d
    push    af
    ld      d, lcd_enable
    out     (c), d
    in      a, (lcd_port_a)
    ld      d, lcd_disable
    out     (c), d
    pop     af
    and     $08
    jp      nz, lcd_busy_again
    ld      d, lcd_all_output
    out     (c), d
    pop     af
    ret
