#ifndef APP_COMMON_H
#define APP_COMMON_H

#include "bdos.h"
#include "os.h"
#include "transient.h"

#define APP_INPUT_BUFFER TRANSIENT_CMDLINE_MAX
#define APP_MAX_ARGS 16
#define APP_HEX_LINE_BUFFER 64

#define app_putc bdos_console_putc
#define app_puts bdos_console_puts
#define app_get_version bdos_get_version
#define app_get_command_line bdos_get_command_line
#define app_exit bdos_exit
#define app_exit_success bdos_exit_success
#define app_put_hex8 os->console_put_hex8
#define app_put_hex16 os->console_put_hex16
#define app_getline os->console_getline
#define app_strcmp os->strcmp
#define app_strchr os->strchr
#define app_strlen os->strlen
#define app_parse_hex_byte os->parse_hex_byte
#define app_parse_hex_word os->parse_hex_word
#define app_parse_address_arg os->parse_address_arg
#define app_parse_hex_byte_arg os->parse_hex_byte_arg
#define app_parse_dec_u8_arg os->parse_dec_u8_arg
#define app_get_args os->get_args
#define app_dump_memory_bytes os->dump_memory_bytes
#define app_lcd_clear os->lcd_clear
#define app_lcd_putc os->lcd_putc
#define app_lcd_puts os->lcd_puts
#define app_lcd_goto os->lcd_goto
#define app_vera_clear os->vera_clear
#define app_vera_putc os->vera_putc
#define app_vera_goto os->vera_goto
#define app_led_count os->led_count
#define app_led_set os->led_set

#endif
