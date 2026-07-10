#ifndef APP_COMMON_H
#define APP_COMMON_H

#include "bios.h"
#include "bdos.h"
#include "jre_util.h"
#include "os.h"
#include "transient.h"

#define APP_INPUT_BUFFER TRANSIENT_CMDLINE_MAX
#define APP_MAX_ARGS 16
#define APP_HEX_LINE_BUFFER 64

#define app_putc bdos_console_putc
#define app_puts bdos_console_puts
#define app_put_hex8 os->console_put_hex8
#define app_put_hex16 os->console_put_hex16
#define app_getline os->console_getline
#define app_strcmp jre_strcmp
#define app_strchr jre_strchr
#define app_strlen jre_strlen
#define app_parse_hex_byte jre_parse_hex_byte
#define app_parse_hex_word jre_parse_hex_word
#define app_parse_address_arg jre_parse_address_arg
#define app_parse_hex_byte_arg jre_parse_hex_byte_arg
#define app_parse_dec_u8_arg jre_parse_dec_u8_arg

int app_get_args(char* buffer, char* argv[], int max_args);
void app_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length);

#endif
