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
#define app_put_dec16 os->console_put_dec16
#define app_put_dec32 os->console_put_dec32
#define app_getline os->console_getline
#define app_strcmp os->strcmp
#define app_strchr os->strchr
#define app_strlen os->strlen
#define app_strcopy os->strcopy
#define app_has_wildcard os->has_wildcard
#define app_wildcard_match os->wildcard_match
#define app_parse_hex_byte os->parse_hex_byte
#define app_parse_hex_word os->parse_hex_word
#define app_parse_address_arg os->parse_address_arg
#define app_parse_hex_byte_arg os->parse_hex_byte_arg
#define app_parse_dec_u8_arg os->parse_dec_u8_arg
#define app_parse_number_arg os->parse_number_arg
#define app_parse_number_u8_arg os->parse_number_u8_arg
#define app_get_args os->get_args
#define app_file_open_read os->file_open_read
#define app_file_read os->file_read
#define app_file_close os->file_close
#define app_file_stat os->file_stat
#define app_file_create_zero os->file_create_zero
#define app_file_delete_zero os->file_delete_zero
#define app_file_rename os->file_rename
#define app_file_write_new os->file_write_new
#define app_dir_create os->dir_create
#define app_dir_remove os->dir_remove
#define app_dir_open os->dir_open
#define app_dir_read os->dir_read
#define app_dir_close os->dir_close
#define app_mem_get_info os->mem_get_info
#define app_mem_get_region os->mem_get_region
#define app_fat_get_volume_label os->fat_get_volume_label
#define app_fat_get_media_info os->fat_get_media_info
#define app_vera_clear os->vera_clear
#define app_vera_putc os->vera_putc
#define app_vera_goto os->vera_goto
#define app_chdir os->chdir
#define app_getcwd os->getcwd

void app_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length);
void app_platform_dump_registers(void);

#endif
