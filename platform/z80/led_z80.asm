PUBLIC _led_init_asm
PUBLIC _led1_on_asm
PUBLIC _led1_off_asm
PUBLIC _led2_on_asm
PUBLIC _led2_off_asm

INCLUDE "io_z80.inc"

_led_init_asm:
    ret

_led1_on_asm:
    in     a, (uart_register_4)
	or %00000100
	out     (uart_register_4), a
	ret

_led1_off_asm:
    in     a, (uart_register_4)
	and %11111011
	out     (uart_register_4), a
	ret

_led2_on_asm:
	in     a, (uart_register_4)
	or %00001000
	out     (uart_register_4), a
	ret

_led2_off_asm:
	in     a, (uart_register_4)
	and %11110111
	out     (uart_register_4), a
	ret
