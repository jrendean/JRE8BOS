PUBLIC _z80_io_read_asm
PUBLIC _z80_io_write_asm

; Port definitions for the 16550 UART.
uart_base       equ     $20

uart_register_0 equ     uart_base + 0
uart_register_1 equ     uart_base + 1
uart_register_2 equ     uart_base + 2
uart_register_3 equ     uart_base + 3
uart_register_4 equ     uart_base + 4
uart_register_5 equ     uart_base + 5
uart_register_6 equ     uart_base + 6
uart_register_7 equ     uart_base + 7

; Port definitions for the 8255 PPI driving the 20x4 LCD.
lcd_port_a      equ     $40
lcd_port_b      equ     $41
lcd_port_c      equ     $42
lcd_control     equ     $43

SECTION code_driver

_z80_io_read_asm:
        push    ix
        ld      c, l
        in      a, (c)
        ld      l, a
        ld      h, 0
        pop     ix
        ret

_z80_io_write_asm:
        push    ix
        ld      c, h
        ld      a, l
        out     (c), a
        pop     ix
        ret
